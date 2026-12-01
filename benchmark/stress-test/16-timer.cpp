#define NODEPP_EVENT_SCHEDULER NODEPP_SCHEDULER_EPOLL

#include <nodepp/nodepp.h>

/*────────────────────────────────────────────────────────────────────────────*/

using namespace nodepp;

/*────────────────────────────────────────────────────────────────────────────*/

void onMain(){
   
    ptr_t<uchar_64> time ({ 0UL }); 

    process::add( coroutine::add( COROUTINE(){
    coBegin coDelay(1000); do {

        auto a = time[0]>uchar_8 (-1) ? 0 : uchar_8 (-1) - time[0];
        auto b = time[0]>uchar_16(-1) ? 0 : uchar_16(-1) - time[0];
        auto c = time[0]>uchar_32(-1) ? 0 : uchar_32(-1) - time[0];
        auto d = time[0]>uchar_64(-1) ? 0 : uchar_64(-1) - time[0];
        
        conio::set_position(0,0); time[0] = process::micros();
        console::log( ">>", process::now()/1000, ">>", time[0], ">>", a );
        console::log( ">>", process::now()/1000, ">>", time[0], ">>", b );
        console::log( ">>", process::now()/1000, ">>", time[0], ">>", c );
        console::log( ">>", process::now()/1000, ">>", time[0], ">>", d );

    } while(0); coAgain
    }));

    conio::clear();

}

/*────────────────────────────────────────────────────────────────────────────*/