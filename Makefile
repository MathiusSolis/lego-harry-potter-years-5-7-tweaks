# LegoHarryPotterYears57Tweaks: build with the i686 MinGW-w64 toolchain (Arch/CachyOS: pacman -S mingw-w64-gcc)
CC      = i686-w64-mingw32-gcc
CFLAGS  = -O2 -Wall -Wextra
LDFLAGS = -shared -s -static-libgcc
VERSION = 0.1

all: LegoHarryPotterYears57Tweaks.asi

LegoHarryPotterYears57Tweaks.asi: src/legoharrypotteryears57tweaks.c
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $<

dist: LegoHarryPotterYears57Tweaks.asi
	@mkdir -p dist
	python3 -c "import zipfile; z=zipfile.ZipFile('dist/LegoHarryPotterYears57Tweaks-$(VERSION).zip','w',zipfile.ZIP_DEFLATED); [z.write(f) for f in ('LegoHarryPotterYears57Tweaks.asi','LegoHarryPotterYears57Tweaks.ini','README.md','README.es.md','LICENSE')]; z.close()"

clean:
	rm -rf LegoHarryPotterYears57Tweaks.asi dist

.PHONY: all dist clean
