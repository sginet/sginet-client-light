#!/bin/sh
# This is for IRIX 5.3 with 'outdated' TGCWare curl (TLS1.0). We must use the AWS API GW domain name supporting TLS_1_0 policy (api-gw-eu01.flexion.ch API requires at least 1.2)
# Note: this is intended for IRIX6 or workstations with an up to date CURL version (TLS1.2)
# Place this file in /usr/sgug/bin/ and make it executable. It will send the ping data to the SGINet API every 12 minutes.
# Add to crontab: */12 * * * * /usr/sgug/bin/sginet-ping.sh
/usr/sgug/bin/sginet-light -p | /usr/tgcware/bin/curl --insecure -H "Content-Type: application/json" -X POST --data-binary @- https://zlpymtpx3c.execute-api.eu-central-1.amazonaws.com/prod/sginet-client