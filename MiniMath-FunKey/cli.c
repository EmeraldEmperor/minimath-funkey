#include <stdio.h>
#include <string.h>
#include "engine.h"
int main(int argc,char **argv){char q[512],a[2048];if(argc>1){answer(argv[1],a,sizeof(a));puts(a);return 0;}while(fgets(q,sizeof(q),stdin)){q[strcspn(q,"\r\n")]=0;answer(q,a,sizeof(a));puts(a);}return 0;}
