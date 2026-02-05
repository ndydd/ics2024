
#include <stdio.h>

int main() {
  NDL_Init(1);
  long t;
  long lasts = 0;
  while(1){
  	t = NDL_GetTicks();
  	if (t - lasts > 0.5*1000){
	  	printf("time: %ld.%06ld\n", t/1000, t % 1000);
	  	lasts = t;	
  	}
  }
  
  return 0;
}

