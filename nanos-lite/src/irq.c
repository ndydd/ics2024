#include <common.h>

void do_syscall(Context *c);
Context* schedule(Context *prev);
//static int timerIdx;

static Context* do_event(Event e, Context* c) {
  //assert(!ienabled());
  switch (e.event) {
    case EVENT_YIELD: 
      //return schedule(c);
      Log("Event Yield Here");
      break;
    case EVENT_IRQ_TIMER:
      // native AM 会产生时钟中断
      // 目前什么都不做，直接返回当前上下文
      //Log("Timer Inter%d", timerIdx++);
      return schedule(c);
    case 4:
      //Same as above
      Log("TIMER EVENT ID 4 TRIGGERED");
      return schedule(c);

    case EVENT_SYSCALL: 
      if (c->GPR1 == -1){
        return schedule(c);
      }
      do_syscall(c); 
      break;
    default: panic("Unhandled event ID = %d", e.event);
  }

  //assert(!ienabled());
  return c;
}

void init_irq(void) {
  Log("Initializing interrupt/exception handler...");
  cte_init(do_event);
}
