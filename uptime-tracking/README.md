# Uptime tracking with sginet-light

Note: For IRIX 6.5.x you should simply install the full sginet-client which comes with up to date TLS/SSL certificates, a service daemon and many additional features.

For IRIX 4 and 5 you most probably don't have the required libraries with up to date TLS/SSL certificates to talk to the SGINet cloud backend. sginet-light can offer two options for this case:

Method                  IRIX 4  | IRIX 5  | IRIX 6
---------------------------------------------------
http-proxy (daemon)     Yes       Yes       Yes
CURL (cron job)         No        Yes       Yes

- http proxy: connection through an unencrypted "http only" proxy to forward requests to the TLS/SSL API of SGINet. You can use the http proxy service provided by flexion, or use a local nginx proxy in your network.

- CURL: (available on IRIX5 and IRIX6) to connect directly to a cloud backend with lower TLS/SSL requirements.

## Uptime tracking: Using http connection through a http proxy or local nginx proxy

- For IRIX 5.3:
You can use the tardist installation package for sginet-light incl. uptime daemon. 
Untar the tardist, then open in swmgr. Make sure you select to install the optional daemon package. Adjust DNS name or ip and port of your nginx proxy in /etc/init.d/sginet-light-daemon.

To activate sginet daemon on startup:
$ chkconfig -f sginet-light-daemon on

- For IRIX 4:
Copy the sginet-light-http executable to /usr/sgug/bin
Copy [sginet-light-daemon](daemon/sginet-light-daemon) to /etc/init.d/sginet-light-daemon
Make the file executable and follow instructions inside to create rc.d symlinks and chkconfig.
Also adjust DNS name or IP and port of your local nginx proxy in /etc/init.d/sginet-light-daemon

If you want to run your own local http proxy:
Install nginx on a local (non-sgi) computer as HTTP proxy to forward plain http requests to the TLS/SSL SGINet API. See [local-nginx-proxy](local-nginx-proxy/sginet-proxy) for a nginx site config file. 
The nginx proxy is supposed to run on a host on your local network, not the IRIX box.
Adjust the hostname or IP in the sginet-light-daemon script to point to your nginx proxy.

## Uptime tracking: Using CURL

No local nginx proxy needed. Use a cron job (12 minutes interval) to trigger the [sginet-ping-TLS_1_0.sh](scripts/sginet-ping-TLS_1_0.sh) script. This script uses a different URL for the SGINet API, which should allow older curl versions to connect using TLS 1.0. (available as long as AWS still allows this)

Note: Please keep the uptime reporting interval at 12 minutes!

For IRIX 6.5.x there is a CURL package in nekoware, and for IRIX 5.3 you can find CURL in tgcware https://jupiterrise.com/tgcware/irix5.3/stable/curl-7.38.0-1.tgc-irix5.3-mips1-tgcware.tardist

