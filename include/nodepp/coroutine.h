/*
 * Copyright 2023 The Nodepp Project Authors. All Rights Reserved.
 *
 * Licensed under the MIT (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://github.com/NodeppOfficial/nodepp/blob/main/LICENSE
 */

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_COROUTINE
#define NODEPP_COROUTINE

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp    { 
struct generator_t  { uchar_64 _time_=0; uchar_64 _state_=0; }; 
namespace coroutine { inline uchar_64& timeout() { thread_local static uchar_64 out; return out; } }}

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { template< class... A > class coroutine_arg_t { 
protected:

    using T = function_t<int,uchar_64&,uchar_64&,A...>;

    struct NODE {
        T        callback; 
        uchar_64 time =0 ;
        uchar_64 state=0 ;
    };  ptr_t<NODE> obj;

public:

    template< class V >
    coroutine_arg_t( const V& callback ) noexcept : obj( 0UL ) { obj->callback = callback; }
    coroutine_arg_t() /*--------------*/ noexcept : obj( 0UL ) {}

    /*─······································································─*/

    void set_state( uchar_64 value ) const noexcept { obj->state = value; }

    uchar_64 get_state() const noexcept { return obj->state; }

    uchar_64 get_delay() const noexcept {
        if( obj->time>0 && obj->time>process::now() )
          { return obj->time - process::now(); }
            return 0ULL;
    }

    /*─······································································─*/

    int operator()( const A&... args ) const { return emit( args... ); }
    
    int emit( const A&... args ) const {
        coroutine::timeout()=get_delay(); 
        if( get_delay()>0 ){ return 2; }
        return obj->callback( obj->state, obj->time, args... );
    }

};}

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp    { using coroutine_t = coroutine_arg_t<>; 
namespace coroutine {

    template< class... T, class V >
    inline coroutine_arg_t<T...> add( V callback ) {
        return coroutine_arg_t<T...>( callback );
    }

    inline coroutine_t add( function_t<int, uchar_64&, uchar_64&> callback ) {
        return coroutine_t( callback );
    }

}}

/*────────────────────────────────────────────────────────────────────────────*/

#endif

/*────────────────────────────────────────────────────────────────────────────*/