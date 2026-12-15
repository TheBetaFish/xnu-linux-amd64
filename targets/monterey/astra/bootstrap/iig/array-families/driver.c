#include <stdio.h>
extern int array_tests(void);
int main(void){int n=array_tests();printf("array_tests=%d\n",n);return n==66?0:1;}
