/*────────────────────────────────────────────────────────────────────────────*/

#include <nodepp/nodepp.h>
#include <nodepp/worker.h>
#include <nodepp/timer.h>
#include <nodepp/tcp.h>
#include <nodepp/fs.h>

/*────────────────────────────────────────────────────────────────────────────*/

using namespace nodepp;

/*────────────────────────────────────────────────────────────────────────────*/

promise_t<socket_t,except_t> client_connector( string_t host, uint port ){ 
return promise_t<socket_t,except_t>([=](
       res_t<socket_t> res, 
       rej_t<except_t> rej
){
    
    auto client = tcp::client();

    if( client.connect( host, port, [=]( socket_t cli ){
        res( cli );
    } ).has_value() ){ return; } 
    
    rej( "something went wrong" );

}); }

promise_t<tcp_t,except_t> server_listener( string_t host, uint port ){
return promise_t<tcp_t,except_t>([=](
       res_t<tcp_t>    res, 
       rej_t<except_t> rej
){
    
    auto server = tcp::server();

    if( server.listen( host, port, nullptr ).has_value() ){
        res( server ); return;
    }   rej( "something went wrong" );

}); }

/*────────────────────────────────────────────────────────────────────────────*/

void server_edge(){ 

    console::log( "SERVER[0]" );
    
    server_listener( "localhost", 8000 )
    
    .then([=]( tcp_t listener ){

        listener.onConnect([=]( socket_t cli ){

            cli.onData([=]( string_t data ){ console::log( ">>", data ); });

            stream::pipe( cli ); timer::add([=](){
                auto msg = regex::format( "hello world! from server ${0}", process::now() );
                return cli.write( msg ) <= 0 ? -1 : 1 ;
            }, 1 );

            console::log( "client connected to server [EDGE]" );

        });

    })
    
    .fail([=]( except_t err ){
        console::error( err ); 
        process::exit (1);
    });
    
}

/*────────────────────────────────────────────────────────────────────────────*/

void server_prxy(){ 

    console::log( "SERVER[1]" );
    
    server_listener( "localhost", 8001 )
    
    .then([=]( tcp_t listener ){

        listener.onConnect([=]( socket_t cli ){

            client_connector( "localhost", 8000 )

            .then([=]( socket_t self ){
                console::log( "client connected to server [PROXY]" );
                stream::duplex( cli, self );
            }).fail([=]( except_t err ){
                console::error( err ); 
                process::exit (1);
            });

        });

    })
    
    .fail([=]( except_t err ){
        console::error( err ); 
        process::exit (1);
    });
    
}

/*────────────────────────────────────────────────────────────────────────────*/

void client_user(){ 

    console::log( "CLIENT[2]" );

    client_connector( "localhost", 8001 )

    .then([=]( socket_t cli ){
        
        console::log( "client connected to server" );

        cli.onData([=]( string_t data ){ console::log( ">>", data ); });

        stream::pipe( cli ); timer::add([=](){
            auto msg = regex::format( "hello world! from client ${0}", process::now() );
            return cli.write( msg ) <= 0 ? -1 : 1 ;
        }, 1 );

    })

    .fail([=]( except_t err ){
        console::error( err ); 
        process::exit (1);
    });
    
}

/*────────────────────────────────────────────────────────────────────────────*/

void onMain() {

    worker::add([=](){ server_prxy(); process::wait(); return -1; });
    worker::add([=](){ server_edge(); process::wait(); return -1; });

    process::yield();

    worker::add([=](){ client_user(); process::wait(); return -1; });

}

/*────────────────────────────────────────────────────────────────────────────*/