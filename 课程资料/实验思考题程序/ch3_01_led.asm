; MPLAB X 5 / MPASM. RD0..RD7 drive the eight active-low LEDs.
; Fosc = 4 MHz. Change DELAY_ROUNDS from 1 to 2 to slow the display.
        LIST      P=16F877A
        #include  <p16f877a.inc>
        __CONFIG  _HS_OSC & _WDT_OFF & _LVP_OFF

DELAY_ROUNDS EQU  d'2'

TEMP_DATA UDATA_SHR
led_mask  RES 1
rounds    RES 1
outer     RES 1
inner     RES 1

RESET_VEC CODE 0x0000
        GOTO      start
MAIN_CODE CODE 0x0005
start:
        BANKSEL   PORTD
        MOVLW     0xFE            ; RD0 low: only the first LED is on
        MOVWF     PORTD           ; preload before enabling outputs
        BANKSEL   TRISD
        CLRF      TRISD
        BANKSEL   PORTD
        MOVLW     0x01
        MOVWF     led_mask        ; one bit denotes the lit LED
show:
        COMF      led_mask,W      ; active-low output
        MOVWF     PORTD
        CALL      delay_led
        BCF       STATUS,C
        RLF       led_mask,F      ; bit 7 moves into carry
        BTFSC     STATUS,C
        BSF       led_mask,0      ; wrap to RD0 before the next port write
        GOTO      show

delay_led:
        MOVLW     DELAY_ROUNDS
        MOVWF     rounds
again:
        MOVLW     d'255'
        MOVWF     outer
outer_loop:
        MOVLW     d'255'
        MOVWF     inner
inner_loop:
        DECFSZ    inner,F
        GOTO      inner_loop
        DECFSZ    outer,F
        GOTO      outer_loop
        DECFSZ    rounds,F        ; each round takes about 196 ms at 4 MHz
        GOTO      again
        RETURN
        END
