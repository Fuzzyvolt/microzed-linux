#!/bin/sh
# The worked example of practice/visual/boot.html: start and stop a second web
# server, which shows the board's log (/var/log) on port 8080.
# On the board: make push-example, then /root/ex03/logweb start
# The page shows everything after this comment, so change both together.

PROG=/usr/sbin/httpd
PIDFILE=/var/run/logweb.pid
OPTS="-f -p 8080 -h /var/log"

start() {
    printf "Starting logweb: "
    start-stop-daemon -S -b -m \
        -p $PIDFILE -x $PROG \
        -- $OPTS
    if [ $? -eq 0 ]; then
        echo "OK"
    else
        echo "FAIL"
    fi
}

stop() {
    printf "Stopping logweb: "
    start-stop-daemon -K \
        -p $PIDFILE -x $PROG
    if [ $? -eq 0 ]; then
        rm $PIDFILE
        echo "OK"
    else
        echo "not running"
    fi
}

case "$1" in
start)
    start
    ;;
stop)
    stop
    ;;
*)
    echo "use start or stop"
    exit 1
    ;;
esac
