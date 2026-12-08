/* Kernel includes. */
#include <FreeRTOS.h>
#include <task.h>
#include <queue.h>
#include <event_groups.h>

/* Library includes. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <pico/stdlib.h>
#include <hardware/dma.h>
#include <hardware/pwm.h>
#include <hardware/irq.h>
#include <hardware/clocks.h>

/* parametros del vco*/
#define fs         6250 // frecuencia de muestreo
#define M      200 //muestras por segmento
#define Ciclos        30       
#define PASO_FREC     5            /* frecuencias que suma o resta cada comando    */
#define f_min   5   
#define f_max   30 
#define PI_F 3.14159265358979f

/* para el goertzel */
static float trama[2][(M * Ciclos)], coef[200], fanlz[200], mag[200];     

/* para la trama */
static volatile int trama_lista, trama_nfrec, trama_dos;

/* para monitoreo por usb */
static volatile int pide_nfrec = 100, pide_dos = 1, vi_fijo = -1;

/* para el dma */
static uint32_t pwm_buf[2][M], spec_buf[256] __attribute__((aligned(256 * 4))), pwm_shift, spec_shift;
static int      ch_pwm[2], ch_spec;

/* objetos de freertos */
static QueueHandle_t      q_pwm;          
static EventGroupHandle_t done;          
static TaskHandle_t       t_goe[2];

/* para ver en terminal */
static volatile uint32_t st_ok, st_perdidas, st_vi, st_segmentos, st_us[2], st_max_us[2], st_sum_us[2], st_n[2];


/**
 * calcula frecuencias y coeficientes
 * @param  n numero de frecuencias
 */
static void set_frecuencias( int n );

/**
 * configura el jaswere
 */
static void setup_hw( void );

/**
 * copia la mag del espector
 * @param  n numero de frecuencias del espectro
 */
static void actualiza_barrido( int n );

/**
 * tarea del nucleo 0: genera el vco
 * @param  Parameter passed to the task. Not used.
 */
static void vcoTask( void *param );

/**
 * tarea de goertzel
 * @param  param 0 = core 0 1 = core 1
 */
static void goertzelTask( void *param );

/**
 * imprime estadisticas en terminal
 * @param  Parameter passed to the task. Not used.
 */
static void statsTask( void *param );

void main( void ){
	stdio_init_all(); // consola por USB

	set_frecuencias( 100 ); // frecuencias analizadas al iniico
	trama_nfrec = 100;
	trama_dos   = 1;

	q_pwm = xQueueCreate( 2, sizeof(uint8_t) );
	done  = xEventGroupCreate();
	xEventGroupSetBits( done, 0x3 );          /* al inicio ambos núcleos están libres */

	TaskHandle_t t_vco;

	xTaskCreate( vcoTask,                 /* The function that implements the task. */
				 "vco",                   /* The text name assigned to the task - for debug only as it is not used by the kernel. */
				 1024,  /* The size of the stack to allocate to the task. */
				 NULL,                      /* The parameter passed to the task - not used in this case. */
				 3,          /* The priority assigned to the task. */
				 &t_vco );                    /* The task handle is not required, so NULL is passed. */
				 
	xTaskCreate( goertzelTask,                 /* The function that implements the task. */
				 "goe0",                   /* The text name assigned to the task - for debug only as it is not used by the kernel. */
				 512,  /* The size of the stack to allocate to the task. */
				 (void *)0,                      /* The parameter passed to the task - not used in this case. */
				 2,          /* The priority assigned to the task. */
				 &t_goe[0] );                    /* The task handle is not required, so NULL is passed. */

	xTaskCreate( goertzelTask,                 /* The function that implements the task. */
				 "goe1",                   /* The text name assigned to the task - for debug only as it is not used by the kernel. */
				 512,  /* The size of the stack to allocate to the task. */
				 (void *)1,                      /* The parameter passed to the task - not used in this case. */
				 2,          /* The priority assigned to the task. */
				 &t_goe[1] );                    /* The task handle is not required, so NULL is passed. */

	xTaskCreate( statsTask,                 /* The function that implements the task. */
				 "stats",                   /* The text name assigned to the task - for debug only as it is not used by the kernel. */
				 1024,  /* The size of the stack to allocate to the task. */
				 NULL,                      /* The parameter passed to the task - not used in this case. */
				 tskIDLE_PRIORITY,          /* The priority assigned to the task. */
				 NULL );                    /* The task handle is not required, so NULL is passed. */

	vTaskCoreAffinitySet( t_vco,    1 << 0 ); // corre en el core 0
	vTaskCoreAffinitySet( t_goe[0], 1 << 0 ); // corre ene l core 0
	vTaskCoreAffinitySet( t_goe[1], 1 << 1 ); // corre en el core 1

	vTaskStartScheduler();
	/* If all is well, the scheduler will now be running, and the following
	line will never be reached.  If the following line does execute, then
	there was insufficient FreeRTOS heap memory available for the Idle and/or
	timer tasks to be created.  See the memory management section on the
	FreeRTOS web site for more details on the FreeRTOS heap
	http://www.freertos.org/a00111.html. */
	for( ;; );
}

static void set_frecuencias( int n ){
	for( int k = 0; k < n; k++ ){
		fanlz[k] = k * fs / (2.0f * (n - 1));
		float omega = 2.0f * PI_F * fanlz[k] / fs;
		coef[k]  = 2.0f * cosf( omega );
		mag[k]   = 0.0f;
	}
}

static void actualiza_barrido( int n ){
	float mmax = 1e-6f;
	for( int k = 0; k < n; k++ ) if( mag[k] > mmax ) mmax = mag[k];

	int ancho = (256 / 2) / n;
	if( ancho < 1 ) ancho = 1;
	int p = 0;
	for( int k = 0; k < n && p < 256; k++ ){
		uint32_t nivel = (uint32_t)(mag[k] / mmax * 2047.0f);
		for( int r = 0; r < ancho && p < 256; r++ ) spec_buf[p++] = nivel << spec_shift;
	}
	while( p < 256 ) spec_buf[p++] = 0;
}

static void irqPwm( void ){
	BaseType_t w = pdFALSE;
	for( uint8_t i = 0; i < 2; i++ ){
		if( dma_hw->ints1 & (1u << ch_pwm[i]) ){
			dma_hw->ints1 = 1u << ch_pwm[i];
			dma_channel_set_read_addr( ch_pwm[i], pwm_buf[i], false );
			xQueueSendFromISR( q_pwm, &i, &w );
		}
	}
	portYIELD_FROM_ISR( w );
}

static uint32_t pwm_level( float y ){    
	int v = (int)((y * 0.95f + 1.0f) * 1023.5f);
	if( v < 0 ) v = 0;
	if( v > 2047 ) v = 2047;
	return (uint32_t)v << pwm_shift;
}

static uint pwm_setup_pin( uint gpio, uint32_t *shift ){
	gpio_set_function( gpio, GPIO_FUNC_PWM );
	uint slice = pwm_gpio_to_slice_num( gpio );
	*shift = (pwm_gpio_to_channel( gpio ) == PWM_CHAN_B) ? 16 : 0;
	pwm_config pc = pwm_get_default_config();
	pwm_config_set_wrap( &pc, 2047 );          /* clk_sys / 2048 de portadora, 11 bits */
	pwm_init( slice, &pc, true );
	return slice;
}

static void setup_hw( void ){
	uint32_t clk = clock_get_hz( clk_sys );

	gpio_init( 16 );
	gpio_set_dir( 16, GPIO_OUT );
	gpio_put( 16, 0 );
	gpio_init( 17 );
	gpio_set_dir( 17, GPIO_OUT );
	gpio_put( 17, 0 );

	uint slice = pwm_setup_pin( 15, &pwm_shift );
	uint slice_spec = pwm_setup_pin( 12, &spec_shift );
	for( int b = 0; b < 2; b++ )
		for( int j = 0; j < M; j++ ) pwm_buf[b][j] = pwm_level( 0.0f );
	for( int p = 0; p < 256; p++ ) spec_buf[p] = 0;

	dma_timer_claim( 0 );
	dma_timer_set_fraction( 0, 1, (uint16_t)(clk / fs) );
	dma_timer_claim( 1 );
	dma_timer_set_fraction( 1, 1, (uint16_t)(clk / 25600) );

	for( int i = 0; i < 2; i++ ) ch_pwm[i] = dma_claim_unused_channel( true );
	for( int i = 0; i < 2; i++ ){
		dma_channel_config c = dma_channel_get_default_config( ch_pwm[i] );
		channel_config_set_transfer_data_size( &c, DMA_SIZE_32 );
		channel_config_set_read_increment( &c, true );
		channel_config_set_write_increment( &c, false );
		channel_config_set_dreq( &c, dma_get_timer_dreq( 0 ) );
		channel_config_set_chain_to( &c, ch_pwm[i ^ 1] );
		dma_channel_configure( ch_pwm[i], &c, &pwm_hw->slice[slice].cc, pwm_buf[i], M, false );
		dma_channel_set_irq1_enabled( ch_pwm[i], true );
	}
	irq_set_exclusive_handler( DMA_IRQ_1, irqPwm );
	irq_set_enabled( DMA_IRQ_1, true );

	ch_spec = dma_claim_unused_channel( true );
	dma_channel_config c = dma_channel_get_default_config( ch_spec );
	channel_config_set_transfer_data_size( &c, DMA_SIZE_32 );
	channel_config_set_read_increment( &c, true );
	channel_config_set_write_increment( &c, false );
	channel_config_set_ring( &c, false, 10 );  
	channel_config_set_dreq( &c, dma_get_timer_dreq( 1 ) );
	dma_channel_configure( ch_spec, &c, &pwm_hw->slice[slice_spec].cc, spec_buf, 0xFFFFFFFFu, true );

	dma_channel_start( ch_pwm[0] );
	
	gpio_init( PICO_DEFAULT_LED_PIN );         /* latido: cambia en cada trama */
	gpio_set_dir( PICO_DEFAULT_LED_PIN, GPIO_OUT );
}

static void vcoTask( void *param ){
	int   llenando = 0, seg = 0, vi = 0, led = 0;

	setup_hw(); // configura el jaswere
	srand( time_us_32() ); // semilla para el rand

	while( true ){
		uint8_t i;
		xQueueReceive( q_pwm, &i, portMAX_DELAY );   
		if ( vi_fijo >= 0 ) {
			vi = vi_fijo;
		} else {
			vi = rand() % 11;
		}
		// para generar el oscilador
		float ciclos = f_min + vi * (f_max - f_min) / 10.0f;
		float w0 = 2.0f * PI_F * ciclos / M;
		float b0 = sinf(w0);
		float a1 = 2.0f * cosf(w0);
		st_vi = vi;
		st_segmentos++;

		float *y = &trama[llenando][seg * M];
		y[0] = b0;
		y[1] = a1 * b0;
		for( int n = 2; n < M; n++ ){
			y[n] = a1 * y[n - 1] - y[n - 2];
		}
		for( int n = 0; n < M; n++ ){
			pwm_buf[i][n] = pwm_level( y[n] );
		}

		if( ++seg < Ciclos ) continue;
		seg = 0;
		led = !led;
		gpio_put( PICO_DEFAULT_LED_PIN, led );

		if( (xEventGroupGetBits( done ) & 0x3) != 0x3 ){
			st_perdidas++; // si no termino a tiempo el goertzel
			continue;
		}
		actualiza_barrido( trama_nfrec ); // cuando termina el espectro

		if( pide_nfrec != trama_nfrec ){ // si se cambia la frecuencia por usb
			set_frecuencias( pide_nfrec );
			trama_nfrec = pide_nfrec;
		}
		trama_dos = pide_dos;

		xEventGroupClearBits( done, 0x3 );
		trama_lista = llenando;
		llenando ^= 1;
		xTaskNotifyGive( t_goe[0] );
		xTaskNotifyGive( t_goe[1] );
	}
}

static void goertzelTask( void *param ){
	const int c = (int)(uintptr_t)param;
	const uint pin = c ? 17 : 16;	

	while( true ){
		ulTaskNotifyTake( pdTRUE, portMAX_DELAY );

		int n  = trama_nfrec;
		int k0 = 0;
		if(trama_dos){ // divide entre ambos cores
			k0 = c * (n / 2);
		} else{
			k0 = 0;
		}
		int k1 = 0;
		if(trama_dos){
			if(c){
				k1 = n;
			} else{
				k1 = n / 2;
			}
		} else{
			if(c == 0){
				k1 = n;
			} else{
				k1 = 0;
			}
		}
		const float *x = trama[trama_lista];

		gpio_put( pin, 1 );
		uint32_t t0 = time_us_32();
		for( int k = k0; k < k1; k++ ){         
			float cf = coef[k], q1 = 0.0f, q2 = 0.0f;
			for( int i = 0; i < (M * Ciclos); i++ ){ //algoritmo de goertzel
				float q0 = x[i] + cf * q1 - q2;
				q2 = q1;
				q1 = q0;
			}
			mag[k] = sqrtf( q1 * q1 + q2 * q2 - cf * q1 * q2 );
		}
		uint32_t dt = time_us_32() - t0;
		gpio_put( pin, 0 );

		st_us[c] = dt;
		st_sum_us[c] += dt;
		st_n[c]++;
		if( dt > st_max_us[c] ) st_max_us[c] = dt;
		if( c == 0 ) st_ok++;
		xEventGroupSetBits( done, 1u << c );
	}
}

static void imprime_espectro( void ){
	int n = trama_nfrec;
	printf( "\nEspectro (%d frecuencias):\n", n );
	for( int k = 0; k < n; k++ ) printf( "%7.1f Hz  %8.1f\n", fanlz[k], mag[k] );
	printf( "\n" );
}

static void atiende_comando( int ch ){
	switch( ch ){
	case '1': pide_dos = 0; printf( "-> Goertzel en un nucleo\n" );  break;
	case '2': pide_dos = 1; printf( "-> Goertzel en dos nucleos\n" ); break;
	case '+':
		if( pide_nfrec + PASO_FREC <= 200 ) pide_nfrec += PASO_FREC;
		printf( "-> %d frecuencias\n", pide_nfrec );
		break;
	case '-':
		if( pide_nfrec - PASO_FREC >= 2 * PASO_FREC ) pide_nfrec -= PASO_FREC;
		printf( "-> %d frecuencias\n", pide_nfrec );
		break;
	case 'f':
		vi_fijo = (vi_fijo < 0) ? 5 : -1;
		if( vi_fijo >= 0 )
			printf( "-> Vi fijo = %d: el pico debe quedar cerca de %.0f Hz\n", vi_fijo,
			        (f_min + vi_fijo * (f_max - f_min) / 10.0f) * fs / M );
		else
			printf( "-> Vi aleatorio\n" );
		break;
	case 's': imprime_espectro(); break;
	case 'r':
		st_ok = st_perdidas = 0;
		st_max_us[0] = st_max_us[1] = 0;
		st_sum_us[0] = st_sum_us[1] = st_n[0] = st_n[1] = 0;
		printf( "-> contadores en cero\n" );
		break;
	default: break;
	}
}

static void statsTask( void *param ){
	vTaskDelay( pdMS_TO_TICKS(1500) );          // retardo para abrir terminal

	while( true ){
		for( int t = 0; t < 20; t++ ){
			int ch = getchar_timeout_us( 0 );
			if( ch != PICO_ERROR_TIMEOUT ) atiende_comando( ch );
			vTaskDelay( pdMS_TO_TICKS(50) );
		}

		int n = trama_nfrec, kmax = 0;          /* frecuencia dominante del último espectro */
		for( int k = 1; k < n; k++ ) if( mag[k] > mag[kmax] ) kmax = k;

		unsigned long t0 = st_us[0] / 1000, t1 = st_us[1] / 1000;
		unsigned long lim = ((uint32_t)((uint64_t)(M * Ciclos) * 1000000u / fs)) / 1000;
		unsigned long p0 = st_n[0] ? st_sum_us[0] / st_n[0] / 1000 : 0;   /* promedio desde 'r' */
		unsigned long p1 = st_n[1] ? st_sum_us[1] / st_n[1] / 1000 : 0;
		printf( "[%s, %d frec] tramas %lu perdidas %lu ms/trama (limite %lu): core0 %lu (prom %lu, max %lu) core1 %lu (prom %lu, max %lu)"
		        " -> en 1 nucleo %lu (%lu%%) | pico %.1f Hz mag %.1f | Vi %lu\n",
		        trama_dos ? "2 nucleos" : "1 nucleo", n,
		        (unsigned long)st_ok, (unsigned long)st_perdidas, lim,
		        t0, p0, (unsigned long)(st_max_us[0] / 1000), t1, p1, (unsigned long)(st_max_us[1] / 1000),
		        t0 + t1, (t0 + t1) * 100 / lim,
		        fanlz[kmax], mag[kmax], (unsigned long)st_vi );
	}
}
