CC       = avr-gcc
OBJCOPY  = avr-objcopy
AVRDUDE  = avrdude

MCU          = atmega2560
# same chip, but avrdude spells it differently
MCU_AVRDUDE  = m2560
CLOCK_SPEED  = 16000000UL
PROGRAMMER   = wiring
PORT         = COM3
BAUD_RATE    = 115200

BONUS_FLAGS =
DEBUG_FLAGS =

SOURCES = main.c fsm.c tick.c servo.c stepper.c keypad.c hall_buttons.c led_panel.c doors.c storage.c buzzer.c
HEADERS = $(wildcard *.h)

.PHONY: compile upload clean

compile: main.elf main.hex

# HEADERS is listed so that editing a .h forces a rebuild — without it you can
# change a header, run make, and end up flashing stale code
main.elf:	${SOURCES} ${HEADERS}
			${CC} -g -Wall -Os -mmcu=${MCU} -DF_CPU=${CLOCK_SPEED} ${BONUS_FLAGS} ${DEBUG_FLAGS} ${SOURCES} -o main.elf

main.hex:	main.elf
			${OBJCOPY} -j .text -j .data -O ihex main.elf main.hex

upload:		main.hex
			${AVRDUDE} -c ${PROGRAMMER} -p ${MCU_AVRDUDE} -P ${PORT} -b ${BAUD_RATE} -D -U flash:w:main.hex:i

clean:
	del /Q main.elf main.hex
