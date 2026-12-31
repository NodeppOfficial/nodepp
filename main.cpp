#include <nodepp/nodepp.h>

using namespace nodepp;

void onMain(){

    event_t<> event;

    process::add([=](){ 
        console::log( "this must be seen in real time", process::now() );
        event.emit(); return 1; 
    });

    event.add( coroutine::add( COROUTINE(){
    coBegin coDelay(1000); do {
        console::log( "this must be seen every second" );
    } while(0); coAgain }));

}