/*
 * Copyright 2023 The Nodepp Project Authors. All Rights Reserved.
 *
 * Licensed under the MIT (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://github.com/NodeppOfficial/nodepp/blob/main/LICENSE
 */

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_HTTPS
#define NODEPP_HTTPS

/*────────────────────────────────────────────────────────────────────────────*/

#include "http.h"
#include "tls.h"

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { class https_t : public ssocket_t {
protected:

    struct DONE { len_t size; uchar state; };
    struct NODE {
        generator::file::line  line ; DONE mode[2];
        generator::http::read  read ;
        generator::http::write write;
    };  ptr_t<NODE> http;

    enum FLAG : uchar {
         HTTP_FLAG_UNKNOWN = 0b00000000,
         HTTP_FLAG_CHUNKED = 0b00000001,
         HTTP_FLAG_STREAM  = 0b00000010,
    };

    void set_http_mode( DONE& mode, header_t header ) const noexcept { 
        mode.state = FLAG::HTTP_FLAG_UNKNOWN ; mode.size = 0UL;
        if( !header.has( "Content-Length"    ) ){
        if( !header.has( "Transfer-Encoding" ) ){ return; } else { 
            
            auto itm = header ["Transfer-Encoding"];
            if ( itm.to_lower_case().find( "chunked" ).null() ){ 
                     mode.state |= FLAG::HTTP_FLAG_UNKNOWN;
            } else { mode.state |= FLAG::HTTP_FLAG_CHUNKED; }

        }} else { 
            mode.size  = string::to_u64( header["Content-Length"] );
            mode.state|= FLAG::HTTP_FLAG_STREAM;
        }
    }

    void set_recv_mode( header_t header ) const noexcept { 
         set_http_mode( http->mode[0], header ); 
    }

    void set_send_mode( header_t header ) const noexcept { 
         set_http_mode( http->mode[1], header ); 
    }

public:

    uint      status = 200;
    string_t  version;
    header_t  headers;

    string_t  search;
    string_t  method;
    string_t  path  ;
    
    /*─······································································─*/

    template< class... T > 
    https_t( T... args ) noexcept : ssocket_t( args... ), http( 0UL ) {}
    
    /*─······································································─*/

    promise_t<string_t,except_t> read_body( ulong timeout=60000UL ) const noexcept {
           auto self = type::bind( this );
    return promise_t<string_t,except_t> ([=](
           res_t<string_t> res, rej_t<except_t> rej
    ){

        auto time = process::now() + timeout;
        auto body = ptr_t<string_t>( 0UL );

        process::add([=](){ 
            
            if( process::now() > time ){ rej( except_t( "timeout reached" ) ); return -1; }

            if( self->http->mode[0].state & FLAG::HTTP_FLAG_STREAM ){

                while( self->is_available() ){
                if   ( self->http->mode[0].size == 0 ){ break; }
                if   ( self->http->read( self.get(),
                       self->get_buffer().data   (), 
                       self->get_buffer().size   (), self->http->mode[0]
                )==1 ){ return 1; }
                    body[0] += string_t( self->get_buffer_data(), self->http->read.data );
                }

            } else { 
                
                while( self->is_available() ){
                if   ( self->http->read( self.get(), 
                       self->get_buffer().data   (), 
                       self->get_buffer().size   (), self->http->mode[0]
                )==1 ){ return 1; }
                    body[0] = string_t( self->get_buffer_data(), self->http->read.data );
                break; }

            }
                
            if( body[0].empty() ){ rej( except_t( "no data" ) ); }
            else /*-----------*/ { res( body[0] ); }

        return -1; });

    }); }

    /*─······································································─*/

    int read_header() noexcept {
        
        thread_local static ptr_t<regex_t> reg ({
            regex_t( "[^ \r]+" ),
            regex_t( "^[^?#]+" ),
            regex_t( "?[^#]+"  )
        }); 
        
        uchar_64 _time_=0, _state_=0; int c=0;
        
    while( (c=([&](){ coBegin

        set_recv_mode( nullptr ); if( is_server() ) { 
        set_send_mode( nullptr ); }
    
        if( !is_available() ) /*--------------*/ { coEnd; } 
        if( http->line(this)==1 ) /*----------*/ { coEnd; } 
        if( http->line.state<=0 ) /*----------*/ { coEnd; }
        if( http->line.data.find("HTTP").null() ){ coEnd; }

        do{ auto base = reg[0].search_all( http->line.data );
        if( base.size()<3 ){ coEnd; }

            auto a = http->line.data.slice_view( base[0][0], base[0][1] );
            auto b = http->line.data.slice_view( base[1][0], base[1][1] );
            auto c = http->line.data.slice_view( base[2][0], base[2][1] );

        if( !string::is_digit(b[0]) ){

            version= c ; method = a ; 
            search = reg[2].match(b);
            path   = reg[1].match(b);

        } else { 
            
            version = a; status  = string::to_uint(b); 
        
        }} while(0); 

        for(;;){ 
        if ( http->line( this )==1 ){ coEnd; } 
        if ( http->line.state > 0  ){

            auto x = http->line.data; 
            auto y = x.find( ": " ); if( y.null() ){ break; }
            auto a = x.slice_view( 0, y[0] ).to_capital_case();
            auto b = x.slice_view( y[1],-1 );

            headers[a] = b;

        } else { break; }}

        http->read.borrow = type::move( get_borrow() ); 
        set_recv_mode( headers ); coStay(0);

    coFinish })())==1 ){
        
        if( is_waiting() ){ process::next(); }

    } return c==0 ? 1 : -1; }
    
    /*─······································································─*/

    void write_header( const string_t& method, const string_t& path, const string_t& version, const header_t& headers ) const noexcept { 
        
        queue_t<string_t> out; set_send_mode( nullptr );

        out.push( string::join( " " , method, path, version ) );

        auto x = headers.raw().first(); while( x!=nullptr ){ 
        auto y = x->next; auto &z = x->data;
               out.push( string::join( ": ", z.first.to_capital_case(), z.second ) );
        x=y; } out.push( "\r\n" ); write( string::join( out, "\r\n" ) );
        
        if( method=="HEAD" ){ close(); return; } set_send_mode( headers );

    }

    /*─······································································─*/

    void write_header( uint status, const header_t& headers ) const noexcept { 
        
        queue_t<string_t> out; set_send_mode( nullptr );

        out.push( string::join( " ", version, status, HTTP_NODEPP::_get_http_status(status) ) );

        auto x = headers.raw().first(); while( x!=nullptr ){ 
        auto y = x->next; auto &z = x->data;
               out.push( string::join( ": ", z.first.to_capital_case(), z.second ) );
        x=y; } out.push( "\r\n" ); write( string::join( out, "\r\n" ) );
        
        if( method=="HEAD" ){ close(); return; } set_send_mode( headers );

    }
    
    /*─······································································─*/

    template< class T > void write_header( const T& fetch, const string_t& path ) const noexcept {
        
        queue_t<string_t> out; set_send_mode( nullptr );

        out.push( string::join( " ", fetch.method, path, fetch.version ) );
        if( !fetch.body.empty() ){ 
             fetch.headers["Content-Length"] = string::to_string( fetch.body.size() );
        }

        auto x = fetch.headers.raw().first(); while( x!=nullptr ){ 
        auto y = x->next; auto &z = x->data;
               out.push( string::join( ": ", z.first.to_capital_case(), z.second ) );
        x=y; } out.push( "\r\n" + fetch.body ); 

        write( string::join( out, "\r\n" ) );
        if( fetch.method == "HEAD" ){ close(); return; } set_send_mode( fetch.headers );

    }
    
    /*─······································································─*/

    virtual int _write( char* bf, const ulong& sx ) const noexcept override {
        if( is_closed() ){ return -1; } if( sx==0 ){ return  0; } auto &md = http->mode[1];
        while( http->write( this, bf, sx, md )==1 ){ return -2; }
        return http->write.data==0 ? -1 : http->write.data;
    }

    virtual int _read ( char* bf, const ulong& sx ) const noexcept override {
        if( is_closed() ){ return -1; } if( sx==0 ){ return  0; } auto &md = http->mode[0];
        while( http->read( this, bf, sx, md ) ==1 ){ return -2; }
        return http->read.data==0 ? -1 : http->read.data;
    }

};}

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { namespace https {

    inline tls_t server( function_t<void,https_t> cb, ssl_t* ssl=nullptr, agent_t* opt=nullptr ){
    return tls_t([=]( https_t cli ){ if( cli.read_header()==1 ){ cb(cli); } }, ssl, opt ); }

    /*─······································································─*/

    inline promise_t<https_t,except_t> fetch ( const fetch_t& fetch, ssl_t* ssl=nullptr, agent_t* opt=nullptr ) {
    auto   agent = type::bind( opt==nullptr ? agent_t() : *opt );
    auto   cert  = type::bind( ssl  ); /*----------------------*/
    return promise_t<https_t,except_t>([=]( res_t<https_t> res, rej_t<except_t> rej ){

        if( !url::is_valid( fetch.url ) ){ rej(except_t("invalid URL")); return; }
             url_t uri = url::parse( fetch.url );

        if( !fetch.query.empty() ){ uri.search=query::format(fetch.query); }
        string_t dip = uri.hostname ; fetch.headers["Connection"] = "close";
        /*-------------------------*/ fetch.headers["Host"] = dip;
        string_t dir = uri.pathname + uri.search + uri.hash;

        auto skt = tls_t([=]( https_t cli ){

            cli.set_timeout ( fetch.timeout ); 
            cli.write_header( fetch, dir  );

        stream::readable( cli, 0UL ).then([=]( https_t cli ){
                
            if( cli.read_header()==-1 ){ 
                rej(except_t("Could not connect to server"));
            }   res(cli);

        }).fail([=]( except_t /*unused*/ ){
            rej(except_t("Could not connect to server"));
        }); }, &cert, &agent );

        skt.onError([=]( except_t error ){ rej(error); });
        skt.connect( uri.rawname, uri.port );

    }); }

}}

/*────────────────────────────────────────────────────────────────────────────*/

#endif

/*────────────────────────────────────────────────────────────────────────────*/