CFLAGS ?= -O2 -Wall -Wextra -pedantic -std=c11
ink-raster: ink.c netpbm.c screens.c output.c raster.h
	$(CC) $(CFLAGS) ink.c netpbm.c screens.c output.c -o $@ -lm -lz
.PHONY: check demo clean
check: ink-raster
	sh check.sh
	python3 test_raster.py
target: target.c
	$(CC) $(CFLAGS) target.c -o $@ -lm
demo: target ink-raster
	./target | ./ink-raster --serpentine --png > floyd.png
	./target | ./ink-raster --method bayer --png > bayer.png
	./target | ./ink-raster --method atkinson --png > atkinson.png
clean:
	rm -f ink-raster target
