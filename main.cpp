#include <nodepp/nodepp.h>
#include <nodepp/http.h>
#include <nodepp/date.h>

using namespace nodepp;

void onMain(){

    queue_t<int> que({ 10 });
    que.move( que.first(), nullptr );
    console::log( que.first()->data );

}