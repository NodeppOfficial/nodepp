/*
 * Copyright 2023 The Nodepp Project Authors. All Rights Reserved.
 *
 * Licensed under the MIT (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://github.com/NodeppOfficial/nodepp/blob/main/LICENSE
 */

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_LOOP
#define NODEPP_LOOP

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_LOOP_ENGINE
#if ( NODEPP_KERNEL==NODEPP_KERNEL_ARDUINO )
    #define NODEPP_LOOP_ENGINE NODEPP_LOOP_LITE
#else
    #define NODEPP_LOOP_ENGINE NODEPP_LOOP_FULL
#endif
#endif

/*────────────────────────────────────────────────────────────────────────────*/

#if ( NODEPP_LOOP_ENGINE == NODEPP_LOOP_FULL )

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { class loop_t {
private:

    using NODE_CLB = function_t<int>;
    using NODE_TASK= pair_t<uchar_64,void*>;
    using NODE_PAIR= pair_t<NODE_CLB,ptr_t<task_t>>;

protected:

    struct NODE {
        queue_t<NODE_PAIR> queue;
        queue_t<void*>     normal;
        queue_t<NODE_TASK> blocked;
    };  ptr_t<NODE> obj;

    /*─······································································─*/

    void* get_nearest_timeout( uchar_64 time ) const noexcept {
    
        auto x = obj->blocked.last(); while( x!=nullptr ){
        if ( time>=x->data.first ){ return x->next; }
             x = x->prev;
        }

    return obj->blocked.first(); }

    /*─······································································─*/

    inline int blocked_queue_next() const {
        
        auto t = process::now();
        auto x = obj->blocked.first(); 

        if( x == nullptr )/**/{ return -1; }
        if( x->data.first> t ){ return -1; } else {
            obj->normal .push ( x->data.second ); 
            obj->blocked.erase( x );
        }
        
    return 1; }

    /*─······································································─*/

    inline int normal_queue_next() const {

        if( obj->normal.empty() ) /*-*/ { return -1; } do {
        if( obj->normal.get()==nullptr ){ return -1; }

        auto x = obj->normal.get(); 
        auto y = obj->queue .as (x->data);
        auto o = obj->normal.get()->next ? 1 : -1;
        
        if( y->data.second->flag & TASK_STATE::USED   ){ 
            obj->normal.next ( ); 
        return 0; }
        
        if( y->data.second->flag & TASK_STATE::CLOSED ){ 
            obj->normal.next ( );
            obj->normal.erase(x);
            obj->queue .erase(y); 
        return 1; } 

        y->data.second->flag |= TASK_STATE::USED;

        uchar_64 d=0; while( ([&](){ do {
            
            do{ int  c = y->data   .first(); 
                auto z = coroutine::getno();

            if( c==1 && ( z.flag & coroutine::STATE::CO_STATE_DELAY ) )
              { d=z.delay; goto GOT3; } switch(c) {
                case  1  : goto GOT1;   break;
                case -1  : goto GOT2;   break;
                case  0  : goto GOT4;   break;
            } } while(0) ;

            break; GOT1:;

                y->data.second->flag &=~ TASK_STATE::USED; 
                obj->normal.next();

            break; GOT2:;

                y->data.second->flag = TASK_STATE::CLOSED;

            break; GOT3:; do {

                y->data.second->flag &=~ TASK_STATE::USED;  

                auto t = process::now() + min( d, uchar_64(uchar_32(-1)) );
                auto z = obj->blocked.as( get_nearest_timeout(t) );
                
                obj->blocked.insert( z, NODE_TASK({ t, y }) );
                obj->normal .erase ( x ); 

            } while(0); break; GOT4:;

        } while(0); return -1; })() >= 0 ){ /*unused*/ }
                    return  o; 
        } while(0); return -1;

    }

public: loop_t() noexcept : obj( 0UL ) {}

    /*─······································································─*/

    void off  ( ptr_t<task_t> address ) const noexcept { clear( address ); }
    void clear( ptr_t<task_t> address ) const noexcept {
        if( address.null() ) /*--------------*/ { return; }
        if( address->flag & TASK_STATE::CLOSED ){ return; }
        if( encoder::pac::btoa( address->auth , (uchar_64) &obj )>0 ){ 
            address->flag = TASK_STATE::CLOSED; 
        }
    }

    /*─······································································─*/

    uchar_32 get_delay() const noexcept { 

        if(!obj->normal .empty() ){ return 0; }
        if( obj->blocked.empty() ){ return 0; }

        auto now = process::now();
        auto raw = obj->blocked.first()->data.first;
        auto out = min( uchar_64(uchar_32(-1)), raw-now );

        return raw > now ? out : 0;
        
    }

    /*─······································································─*/

    ulong size() const noexcept { return obj->queue.size  (); }

    bool empty() const noexcept { return obj->queue.empty (); }

    /*─······································································─*/

    inline int next() const /*--*/ { 
        /*--*/ blocked_queue_next();
        return normal_queue_next ();
    }

    void clear() const noexcept { 
        obj->queue  .clear(); 
        obj->normal .clear(); 
        obj->blocked.clear(); 
    }

    /*─······································································─*/

    template< class T, class... V >
    ptr_t<task_t> add( T cb, const V&... args ) const noexcept {
    ptr_t<task_t> tsk( 0UL, task_t() ); 

        function_t<int,V...> clb ( cb );

        obj->queue .push({[=](){ return clb(args...); }, tsk });
        obj->normal.push( obj->queue.last() ); 

        tsk->auth = encoder::pac::atob( (uchar_64) obj->queue.last(), (uchar_64) &obj );
        tsk->flag = TASK_STATE::OPEN  ;

    return tsk; }

};}

/*────────────────────────────────────────────────────────────────────────────*/

#else

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { class loop_t {
private:

    using NODE_CLB = function_t<int>;
    using NODE_PAIR= pair_t<NODE_CLB,ptr_t<task_t>>;

protected:

    struct NODE {
        queue_t<NODE_PAIR> queue ;
    };  ptr_t<NODE> obj;

public: loop_t() noexcept : obj( 0UL ) {}

    /*─······································································─*/

    void off  ( ptr_t<task_t> address ) const noexcept { clear( address ); }
    void clear( ptr_t<task_t> address ) const noexcept {
        if( address.null() ) /*--------------*/ { return; }
        if( address->flag & TASK_STATE::CLOSED ){ return; }
        if( encoder::pac::btoa( address->auth , (uchar_64) &obj )>0 ){ 
            address->flag = TASK_STATE::CLOSED; 
        }
    }

    /*─······································································─*/

    uchar_32 get_delay() const noexcept { return 0; }

    /*─······································································─*/

    void clear() const noexcept { obj->queue.clear(); }

    ulong size() const noexcept { return obj->queue.size  (); }

    bool empty() const noexcept { return obj->queue.empty (); }

    /*─······································································─*/

    int next() const {

        if( obj->queue.empty() ) /*-*/ { return -1; } do {
        if( obj->queue.get()==nullptr ){ return -1; }

        auto x = obj->queue.get();
        auto o = obj->queue.get()->next ? 1 : -1;
        
        if( x->data.second->flag & TASK_STATE::USED   ){ 
            obj->queue.next ( ); 
        return 0; }
        
        if( x->data.second->flag & TASK_STATE::CLOSED ){ 
            obj->queue.erase(x); 
        return 1; } 

        x->data.second->flag |= TASK_STATE::USED;

        while( ([&](){ do {
            
            do{ int c=x->data.first(); switch(c) {
                case  1 : goto GOT1; break;
                case -1 : goto GOT2; break;
                case  0 : goto GOT3; break;
            } } while(0);

            break; GOT1:;

                x->data.second->flag &=~ TASK_STATE::USED; 
                obj->queue.next();

            break; GOT2:;

                x->data.second->flag = TASK_STATE::CLOSED;

            break; GOT3:;

        } while(0); return -1; })() >= 0 ){ /*unused*/ }
                    return  o; 
        } while(0); return -1;

    }

    /*─······································································─*/

    template< class T, class... V >
    ptr_t<task_t> add( T cb, const V&... args ) const noexcept {
    ptr_t<task_t> tsk( 0UL, task_t() ); 

        function_t<int,V...> clb ( cb );
        obj->queue.push({[=](){ return clb(args...); }, tsk });

        tsk->auth = encoder::pac::atob( (uchar_64) obj->queue.last(), (uchar_64) &obj );
        tsk->flag = TASK_STATE::OPEN  ;

    return tsk; }

};}

/*────────────────────────────────────────────────────────────────────────────*/

#endif
#endif

/*────────────────────────────────────────────────────────────────────────────*/