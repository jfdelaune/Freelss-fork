PREFIX ?= /usr/local
JOBS   ?= $(shell nproc 2>/dev/null || echo 2)

all:
	+$(MAKE) -j$(JOBS) -C src

mock:
	+$(MAKE) -j$(JOBS) -C src MOCK=1

clean:
	+$(MAKE) clean -C src

install: all
	install -D -m 755 src/freelss $(DESTDIR)$(PREFIX)/bin/freelss
	install -D -m 644 config/freelss.service $(DESTDIR)/etc/systemd/system/freelss.service

# Install and start FreeLSS automatically at boot
startup: install
	-rm -f /etc/init.d/freelss
	-update-rc.d freelss remove 2>/dev/null
	systemctl daemon-reload
	systemctl enable freelss
	systemctl restart freelss
	@echo "FreeLSS is running: http://$$(hostname).local/"

uninstall:
	-systemctl disable --now freelss
	rm -f $(DESTDIR)$(PREFIX)/bin/freelss $(DESTDIR)/etc/systemd/system/freelss.service
	-systemctl daemon-reload

# Run in the foreground (Ctrl+C to stop)
run: all
	sudo ./src/freelss

stop:
	-sudo systemctl stop freelss

.PHONY: all mock clean install startup uninstall run stop
