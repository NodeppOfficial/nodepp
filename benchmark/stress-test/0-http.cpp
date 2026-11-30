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

    if( cli.method == "POST" && cli.headers.has("Content-Length") ){
        ulong len=string::to_ulong( cli.headers["Content-Length"] );
        
        ptr_t<ulong> tmp ( 0UL );
        ptr_t<generator::file::read> _read_ ( 0UL );

        process::add( coroutine::add( COROUTINE(){
        coBegin

            while( !cli.is_closed() && *tmp < len ){
            if   ( (*_read_)( &cli, len - *tmp )==1 ){ coNext; }
            //  console::log( "stamp", _read_->data.size(), _read_->data );
            *tmp += _read_->data.size(); }

            cli.write( string::format( "[POST]: message-size: %d", len ) );
            cli.close();

        coFinish
        }));

    } else {

        cli.write( "[GET]: DONE - hello world!" );

    }

}); }

/*────────────────────────────────────────────────────────────────────────────*/

inline void start_http_client(){

    file_t  file ( "LICENSE", "r" ); counter.add(1);
    fetch_t arg;
            arg.url    = rand()%2==0 ? "http://localhost:8000" : "http://[localhost]:8000";
            arg.method = rand()%2==0 ? "POST" : "GET";
            arg.body   = file.read();
            arg.headers= header_t({
                { "content-length", string::format( "%lu", file.size() ) }
            });

    http::fetch( arg )

    .finally([=](){ counter.sub(1); })

    .then   ([=]( http_t cli ){
        console::log( ">>", cli.read() );
    })

    .fail   ([=]( except_t err ){
        console::error( err.what() );
    });

}

/*────────────────────────────────────────────────────────────────────────────*/

void onMain(){
        
    worker::add([=](){

        tcp_t server = start_http_server();

        server.listen( "[::0]", 8000, [=]( socket_t ){
            console::log( ">> server started" );
        });

    process::wait(); return -1; }); 

    process::add([=](){
    if( counter.get() < NODEPP_MAX_BATCH_SIZE ){ return 1; }
    start_http_client(); return 1; });

}

/*────────────────────────────────────────────────────────────────────────────*/
// BUGFIXED