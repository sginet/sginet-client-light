#!/bin/sh
# Note: this is intended for IRIX6 or workstations with an up to date CURL version (TLS1.2)
# Place this file in /usr/sgug/bin/ and make it executable. It will send the ping data to the Sginet API every 12 minutes.
# Add to crontab: */12 * * * * /usr/sgug/bin/sginet-ping.sh
PATH=/usr/sbin:/sbin:/usr/bin:/bin:/usr/etc:/usr/sgug/bin:/usr/nekoware/bin
export PATH
SHELL=sh
export SHELL
HOME=/
export HOME
sginet-light -p | curl -H "Content-Type: application/json" -X POST --data-binary @- https://api-gw-eu01.flexion.ch/sginet/prod/sginet-client
