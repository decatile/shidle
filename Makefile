all: compile install configure

compile:
	cc -o shidle client.c
	cc -o shidled daemon.c $$(pkg-config libsystemd --libs)

install:
	mkdir -p /usr/local/bin /usr/local/libexec
	install -oroot -groot -m0755 shidle /usr/local/bin/
	install -oroot -groot -m0755 shidled /usr/local/libexec/

configure:
	install -oroot -groot -m0644 shidled.service /etc/systemd/system
	install -oroot -groot -m0644 shidled.socket /etc/systemd/system
	groupadd -fr shidle
	systemctl daemon-reload
	systemctl enable --now shidled.socket
