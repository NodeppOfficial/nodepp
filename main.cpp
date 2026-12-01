#define NODEPP_EVENT_SCHEDULER NODEPP_SCHEDULER_IOURING

/*────────────────────────────────────────────────────────────────────────────*/

#include <nodepp/nodepp.h>
#include <nodepp/worker.h>
#include <nodepp/http.h>
#include <nodepp/date.h>

/*────────────────────────────────────────────────────────────────────────────*/

using namespace nodepp;
atomic_t<int> counter;

/*────────────────────────────────────────────────────────────────────────────*/

inline tcp_t start_http_server(){
return http::server([=]( http_t cli ){

    cli.write_header( 200, header_t({
        { "content-type", "text/html" }
    }) );

    cli.write( "[GET]: DONE - hello world!" );

}); }

/*────────────────────────────────────────────────────────────────────────────*/

void onMain(){
        
    tcp_t server = start_http_server();

    server.listen( "[::0]", 8000, [=]( socket_t ){
        console::log( ">> server started" );
    });

}

/*────────────────────────────────────────────────────────────────────────────*/
// BUGFIXED