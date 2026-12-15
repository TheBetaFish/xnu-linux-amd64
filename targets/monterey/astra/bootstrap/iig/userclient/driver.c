#include <stdio.h>
extern int client_tests(void);
int main(void){int n=client_tests();printf("client_tests=%d\n",n);return n==60?0:1;}
