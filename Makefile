CC=gcc
CFLAGS=-Wall -Wextra -O2
TARGET=clevo_fan
SRC=src/clevo_fan.c
PREFIX=/usr/local
BINDIR=$(PREFIX)/bin
SYSTEMDDIR=/etc/systemd/system

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC)

install: all
	install -m 755 $(TARGET) $(BINDIR)/
	install -m 755 fan_monitor.py $(BINDIR)/
	cp fan-control.service $(SYSTEMDDIR)/
	systemctl daemon-reload

clean:
	rm -f $(TARGET)

uninstall:
	rm -f $(BINDIR)/$(TARGET)
	rm -f $(BINDIR)/fan_monitor.py
	rm -f $(SYSTEMDDIR)/fan-control.service
	systemctl daemon-reload
