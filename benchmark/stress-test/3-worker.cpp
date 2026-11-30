/*────────────────────────────────────────────────────────────────────────────*/

#include <nodepp/nodepp.h>
#include <nodepp/worker.h>
#include <nodepp/timer.h>
#include <nodepp/atomic.h>

/*────────────────────────────────────────────────────────────────────────────*/

using namespace nodepp;

/*────────────────────────────────────────────────────────────────────────────*/

atomic_t<int> counter = 0;

void onWorker(){

    process::add( coroutine::add( COROUTINE(){
    coBegin

        while( true ){
            console::log( "hello world", counter.add(1) );
        coDelay( rand() % 1000 ); process::clear(); }

    coFinish
    }));

}

/*────────────────────────────────────────────────────────────────────────────*/

void onMain(){

    process::add( coroutine::add( COROUTINE(){
    coBegin

        while( true ){ 
        while( process::size() > NODEPP_MAX_BATCH_SIZE ){ coDelay(100); }

            worker::add([=](){
                console::log( "--->", process::size() );
                onWorker ();
            process::wait(); return -1; });

        coNext; }

    coFinish
    }));

}

/*────────────────────────────────────────────────────────────────────────────*/
// BUGFIXED