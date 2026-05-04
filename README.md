# SGINet light client

2026-05-04

sginet-light is a small tool used to register your SGI box (running IRIX 4, 5 or 6) on [sginet.flexion.io](https://sginet.flexion.io), as an alternative to the full [sginet-client](https://sginet.flexion.io/#/download) (for IRIX 6.5.x only).

This "light" client does not need an active internet connection for registration and does not need any additional libraries. Best for IRIX version 5 and below.

Note: sginet-light does not contain all the features of the "full" sginet client, like ncurses interface, system list, screenshots, system advisor, shoutbox etc.

sginet-light can also be used for uptime tracking (daemon, or cron job), but for IRIX 6.5.x the sginet-client (full version) is recommended and comes with more features.


## Register your SGI computer on SGINet

To register your SGI box, run the provided binary in the Releases matching your IRIX version (or compile from source if you don't trust me) and pipe the output into a json file:

  ./sginet-light > myHINV.json

Now transfer this json file to your computer (FTP, NSF, or simply copy the json string from a telnet terminal), visit sginet.flexion.io in a modern browser and paste the content of the json file in the "upload HINV" dialog on the systems list page.


## Uptime tracking

When you have registered your SGI computer on sginet.flexion.io, you can also use sginet-light for uptime tracking in the [systems list](https://sginet.flexion.io/#/systems/list). A daemon or cronjob will periodically report uptime to the cloud API. This currently works on IRIX 4, IRIX 5 and IRIX 6.

See [Uptime tracking README](uptime-tracking/README.md) for instructions.
