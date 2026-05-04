/*  SGINet LIGHT client

    Intended for older IRIX releases without current TLS/SSL support.

    - prints hinv JSON payload to stdout
    - can be used to POST uptime to a local HTTP proxy

    Use SGI MIPSPro / cc compiler, depending on IRIX version.

    (c) flexion - https://sginet.flexion.io
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/sysinfo.h>
#include <sys/syssgi.h>
#include <sys/sysmp.h>
#include <invent.h>
#include <sys/utsname.h>

#include <sys/procfs.h>  /* for uptime calc */
#include <fcntl.h> /* for irix 5 files */

/* for IRIX 4 uptime from cpu ticks */
#ifdef IRIX4

#include <sys/times.h>
#include <time.h>
#ifndef _SSIZE_T_DEFINED
typedef long ssize_t;  /* or ptrdiff_t if available */
#define _SSIZE_T_DEFINED
#endif

#endif

/* for http request */
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <netinet/in.h>

#define CLIENT_VERSION "V20260221-1620-LIGHT"
#define MODE_DAEMON 8
#define MODE_HTTP_PING 9
#define MODE_PINGONLY 10
#define MODE_STANDALONE_HINV 11

char hostname[256] = "sginet-client-proxy.indy.flexion.ch";
char port[8] = "8077";
const char *path = "/sginet/prod/sginet-client";

int G_MODE = MODE_STANDALONE_HINV;
int debug = 0;
char G_CLIENTID[64] = {0};

int getCPUCount();
int readHINVCmd(char* cmd, char* returnValue);
void getHostname(char* buffer, size_t size);
void generatePayload(int mode);
void getOSRelease(char* buffer);
void getSYSID(char* buffer);
void getIPModel(char* buffer);
void printHINV();
void printINVArray();
void error_usage();
void argParser(int argc, char* argv[]);

static void init_daemon() {
    pid_t pid;
    pid = fork();
    if (pid < 0) exit(EXIT_FAILURE);
    if (pid > 0) exit(EXIT_SUCCESS); /* terminates this process but forked daemon will stay alive */
    if (setsid() < 0) exit(EXIT_FAILURE); /* daemon process is the leader now */

    pid = fork(); /* fork again */
    if (pid < 0) exit(EXIT_FAILURE);
    if (pid > 0) exit(EXIT_SUCCESS);
}

int getUptime() {
#ifdef IRIX4
    struct tms t;
    clock_t ticks = times(&t);
    long hz = sysconf(_SC_CLK_TCK);
    if (ticks == (clock_t)-1) {
        return 0;
    }
    if (hz <= 0) {
        return 0;
    }
    return (long)(ticks / hz);
#else
    struct timeval currTime;
    int fd;
    prpsinfo_t info;
    fd = open("/proc/pinfo/0000000001", O_RDONLY, 0);  /* use 1st process to get uptime */
    if (fd == -1) return 0;

    if (ioctl(fd, PIOCPSINFO, &info) == -1) {
        close(fd);
        return 0;
    }
    if (close(fd) == -1) return 0;
    gettimeofday(&currTime, NULL);
    return (int)difftime(currTime.tv_sec, info.pr_start.tv_sec);
#endif
}

int readHINVCmd(char* cmd, char* returnValue) {
    char buffer[1000];
    FILE *pipe;
    int len;

    pipe = popen(cmd, "r");
    if (NULL == pipe) return 1;

    fgets(buffer, sizeof(buffer), pipe);

    len = strlen(buffer);
    buffer[len - 1] = '\0';
    pclose(pipe);

    sprintf(returnValue, "%s", buffer);
    return 0;
}
void getIPModel(char* buffer) {
    struct utsname sysbuf;
    if (uname(&sysbuf) < 0) {
        sprintf(buffer, "-");
    } else {
        sprintf(buffer, "%.4s", sysbuf.machine);
    }
}
void getSYSID(char* buffer) {
    char sb[MAXSYSIDSIZE];
    syssgi(SGI_SYSID, &sb);
    sprintf(buffer, "%x%x%x%x%x%x%x%x%x%x%x",sb[0],sb[1],sb[2],sb[3],sb[4],sb[5],sb[6],sb[7],sb[8],sb[9],sb[10]);
}
void error_usage() {
    fprintf(stderr, "SGINet client LIGHT | flexion | Version: %s\n\n", CLIENT_VERSION);
    fprintf(stderr, "Options:\n");
    fprintf(stderr, "  -i  show SYSID\n");
    fprintf(stderr, "  -p  ping\n");
    fprintf(stderr, "  -P  HTTP uptime ping\n");
    fprintf(stderr, "  -s  run as daemon\n");
    fprintf(stderr, "      for -P and -s also add --proxyhost local-nginx-proxy --port 80\n");
    fprintf(stderr, "\n");
    exit(EXIT_FAILURE);
}
void argParser(int argc, char* argv[]) {
    int i;

    for (i = 1; i < argc; i++) {
        if (argv[i][0] != '-') {
            error_usage();
        }

        /* long option: --proxyhost */
        if (strncmp(argv[i], "--", 2) == 0) {
            if (strcmp(argv[i], "--proxyhost") == 0) {
                if (i + 1 >= argc) {
                    error_usage(); /* missing proxyhost */
                }
                strncpy(hostname, argv[i + 1], sizeof(hostname) - 1);
                hostname[sizeof(hostname) - 1] = '\0';
                i++;  /* read proxyhost arg */
                continue;
            } else if (strcmp(argv[i], "--port") == 0) {
                if (i + 1 >= argc) {
                    error_usage(); /* missing port */
                }
                strncpy(port, argv[i + 1], sizeof(port) - 1);
                port[sizeof(port) - 1] = '\0';
                i++;  /* read port arg */
                continue;
            } else {
                /* error_usage(); */
            }
        }

        /* short options: -i, -p, -P */
        if (strlen(argv[i]) != 2) {
            error_usage();
        }

        switch (argv[i][1]) {
        case 'i': {
            char sysidbuf[64];
            getSYSID(sysidbuf);
            printf("SYS_ID: %s\n", sysidbuf);
            exit(EXIT_SUCCESS);
        }
        case 'p':
            if (debug) printf("PING MODE\n");
            G_MODE = MODE_PINGONLY;
            break;
        case 's':
            if (debug) printf("DAEMON MODE\n");
            G_MODE = MODE_DAEMON;
            break;
        case 'P':
            if (debug) printf("HTTP PING MODE\n");
            G_MODE = MODE_HTTP_PING;
            break;

        case 'd':
            debug = 1;
            break;

        default:
            error_usage();
        }
    }
}
void getOSRelease(char* buffer) {
    struct utsname sysbuf;
    if (uname(&sysbuf) < 0) {
        sprintf(buffer, "-");
    } else {
        sprintf(buffer, "%.6s %.6s", sysbuf.sysname, sysbuf.release);
    }
}
void getHostname(char* buffer, size_t size) {
    int ret;
    ret = gethostname(&buffer[0], size - 1);
    if (ret == -1) return;
    buffer[size - 1] = '\0';
}
int getCPUCount() {
    long int s;
    s = sysmp(MP_NPROCS);
    return s;
}
void printINVArray() {
        int icnt = 0;
        inventory_t* iptr;
        setinvent();
        iptr = getinvent();
        while (iptr) {
            if (icnt > 0) printf(",");
            icnt++;
            printf("{");
                
#ifdef IRIX4
                /* IRIX4 does not have the inv_ prefix in cpu_inv_s */
                if (iptr->class == INV_PROCESSOR && iptr->type == INV_CPUCHIP) {   
                    struct cpu_inv_s *cpuinfo;
                    cpuinfo = (struct cpu_inv_s *) &iptr->state;
                    printf("\"cpufq\": %i,",cpuinfo->cpufq);
                    printf("\"cpuflavor\": %i,",cpuinfo->cpuflavor);
                    printf("\"sdsize\": %i,",cpuinfo->sdsize);
                }
                printf("\"class\": %i,", iptr->class);
                printf("\"state\": %i,", iptr->state);
                printf("\"type\": %i", iptr->type);

#else /* IRIX 5 */
                if (iptr->inv_class == INV_PROCESSOR && iptr->inv_type == INV_CPUCHIP) {                   
                    struct cpu_inv_s *cpuinfo;
                    cpuinfo = (struct cpu_inv_s *) &iptr->inv_state;
                    printf("\"cpufq\": %i,",cpuinfo->cpufq);
                    printf("\"cpuflavor\": %i,",cpuinfo->cpuflavor);
                    printf("\"sdsize\": %i,",cpuinfo->sdsize);
                    /* missing in irix5.3 and below 
                    printf("\"sdfreq\": %i,",cpuinfo->sdfreq);
                    */
                }
                printf("\"class\": %i,", iptr->inv_class);
                printf("\"state\": %i,", iptr->inv_state);
                printf("\"type\": %i", iptr->inv_type);
#endif

            printf("}");
            iptr = getinvent();
        }
	endinvent();
}

int http_post_json(const char *host, const char *port, const char *path, const char *json_body) {
    int sockfd = -1;
    int ret = -1;
    char header[2048];
    int header_len;
    size_t body_len;
    size_t sent;
    ssize_t n;
    char recBuf[4096]; /* http response buffer */
    char **addrp;

    struct sockaddr_in sa;
    struct hostent *hostinfo;
    struct in_addr addr;
    
    int iPort = atoi(port);
    hostinfo = gethostbyname(host);
    
    if (hostinfo == NULL) {
        fprintf(stderr, "gethostbyname failed for %s (h_errno=%d)\n", host, h_errno);
        exit(1);
    }

    /* Iterate over all addresses in h_addr_list */
    addrp = hostinfo->h_addr_list;
    for (; addrp && *addrp != 0 ; addrp++) {
        memcpy(&addr, *addrp, sizeof(addr));
        memset(&sa, 0, sizeof(sa));
        sa.sin_family = AF_INET;
        sa.sin_port = htons(iPort);
        sa.sin_addr = addr;

        sockfd = socket(AF_INET, SOCK_STREAM, 0);
        if (sockfd < 0) {
            perror("[HTTP] Socket error");
            continue; /* try next address */
        }

        if (connect(sockfd, (struct sockaddr *)&sa, sizeof(sa)) == 0) {
            if (debug) printf("[HTTP] Connected\n");
            break;
        }

        /* connect failed, close and try next */
        perror("[HTTP] Connection failed");
        close(sockfd);
        sockfd = -1;
    }

    if (sockfd == -1) {
        fprintf(stderr, "[HTTP] Could not connect to http://%s:%s\n", host, port);
        goto cleanup;
    }

    /* Build HTTP POST request */
    body_len = strlen(json_body);
    header_len = sprintf(
        header,
        "POST %s HTTP/1.1\r\n"
        "Host: %s\r\n"
        "User-Agent: sginet-light/1.0\r\n"
        "Content-Type: application/json\r\n"
        "Content-Length: %i\r\n"
        "Connection: close\r\n"
        "\r\n",
        path, host, body_len
    );

    if (header_len < 0 || (size_t)header_len >= sizeof(header)) {
        perror("[HTTP] Header too large");
        goto cleanup;
    }

    if (debug) {
        printf("--- REQUEST START ---\n");
        printf("%s", header);
        printf("%s", json_body);
        printf("\n--- REQUEST END ---\n");
    }

    /* Send header */
    sent = 0;
    while (sent < (size_t)header_len) {
        n = send(sockfd, header + sent, header_len - sent, 0);
        if (n <= 0) {
            perror("[HTTP] Error in send header");
            goto cleanup;
        }
        sent += (size_t)n;
    }

    /* Send body */
    sent = 0;
    while (sent < body_len) {
        ssize_t n = send(sockfd, json_body + sent, body_len - sent, 0);
        if (n <= 0) {
            perror("[HTTP] Error in send body");
            goto cleanup;
        }
        sent += (size_t)n;
    }
    
    
    /* Read response */
    while ((n = recv(sockfd, recBuf, sizeof(recBuf) - 1, 0)) > 0) {
        recBuf[n] = '\0';
        /* fputs(recBuf, stdout); */
    }
    if (n < 0) {
        perror("[HTTP] Error in recv");
        goto cleanup;
    }
    if (debug) printf("\n[HTTP] Response: %s\n\n", recBuf);
    ret = 0;

cleanup:
    if (sockfd != -1) close(sockfd);
    return ret;
}
void printHINV() {
    char hostname[32];
    char OSRelease[32];
    char ipmodel[5];
    char hinvCPU[1000];
    char hinvProcessor[1000];

    getHostname(hostname, sizeof(hostname));
    getOSRelease(OSRelease);
    getIPModel(ipmodel);

    printf("\"hinv\": {");
        printf("\"ipmodel\": \"%s\",", ipmodel);
        printf("\"cpucount\": %i,", getCPUCount());
        printf("\"osrelease\": \"%s\",", OSRelease);
        printf("\"machinename\": \"%s\",", hostname);

        if (readHINVCmd("hinv -t cpu", hinvCPU) == 0) {
            printf("\"cpu\": \"%s\",", hinvCPU);
        }
        /* try to read MHZ first, then GHZ */
        if (readHINVCmd("hinv -c processor | grep -i 'MHZ'", hinvProcessor) == 0) {
            if (strlen(hinvProcessor) < 1) {
                readHINVCmd("hinv -c processor | grep -i 'GHZ'", hinvProcessor);
            }
            printf("\"processor\": \"%s\",", hinvProcessor);
        }
        
        printf("\"inv\": [");
            printINVArray();
        printf("]");      
    printf("}"); 
}
void printPayload(int mode) {
    printf("{");
        if (mode == MODE_STANDALONE_HINV) {
            printf("\"action\": \"hinv-upload\",");
            printHINV();
            printf(",");
        } else {
            printf("\"action\": \"ping-light\",");
        }
        printf("\"version\": \"%s\",", CLIENT_VERSION);
        printf("\"clientID\": \"%s\",", G_CLIENTID);
        printf("\"uptime\": %i,", getUptime());
        printf("\"format\": 1");
    printf("}\n");
}
void HTTPPostPing() {
    char bufOut[2048];
    int iUptime = getUptime();
    
    sprintf(bufOut, 
        "{\"action\": \"ping-light\", \"version\": \"%s\",\"clientID\": \"%s\",\"uptime\": %i,\"format\": 1}",
        CLIENT_VERSION, G_CLIENTID, iUptime
    );
    if (debug) {
        printf("[HTTP] POST to http://%s:%s%s\n", hostname, port, path);
        printf("[HTTP] POST Payload: %s\n", bufOut);
    }
    if (http_post_json(hostname, port, path, bufOut) != 0) {
        fprintf(stderr, "[HTTP] POST to http://%s:%s%s failed\n", hostname, port, path);
        return;
    }
}
int main(int argc, char* argv[]) {
    argParser(argc, argv);
    getSYSID(G_CLIENTID);
    if (G_MODE == MODE_HTTP_PING) {
        HTTPPostPing();
    } else if (G_MODE == MODE_DAEMON) {
        /* init.d daemon mode, send ping every 12 minutes */
        /* daemonize in a forked task */
        init_daemon();
        while (1) {
            HTTPPostPing();
            sleep(720); /* 12 minutes */
        }
    } else {
        printPayload(G_MODE);
    }
    return EXIT_SUCCESS;
}
