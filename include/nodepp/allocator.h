/*
 * Copyright 2023 The Nodepp Project Authors. All Rights Reserved.
 *
 * Licensed under the MIT (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://github.com/NodeppOfficial/nodepp/blob/main/LICENSE
 */

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_ALLOCATOR
#define NODEPP_ALLOCATOR

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_MEMORY_MALLOC_CALLBACK 
#define NODEPP_MEMORY_MALLOC_CALLBACK ::malloc
#endif

#ifndef NODEPP_MEMORY_CALLOC_CALLBACK
#define NODEPP_MEMORY_CALLOC_CALLBACK ::calloc
#endif

#ifndef NODEPP_MEMORY_RELLOC_CALLBACK
#define NODEPP_MEMORY_RELLOC_CALLBACK ::realloc
#endif

#ifndef NODEPP_MEMORY_FREE_CALLBACK
#define NODEPP_MEMORY_FREE_CALLBACK   ::free
#endif

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_MEMORY_TRIM_CALLBACK

    #if defined(__GLIBC__)
        #include <malloc.h>
        #define NODEPP_MEMORY_TRIM_CALLBACK ([](){ malloc_trim(0); })
    #elif NODEPP_OS == NODEPP_OS_BROWSER
        #include <emscripten/emmalloc.h>
        #define NODEPP_MEMORY_TRIM_CALLBACK ([](){ malloc_trim(0); })
    #elif NODEPP_OS == NODEPP_OS_WINDOWS
        #include <windows.h>
        #define NODEPP_MEMORY_TRIM_CALLBACK ([](){ HeapCompact( GetProcessHeap(), 0 ); })
    #elif NODEPP_OS == NODEPP_OS_APPLE
        #include <malloc/malloc.h>
        #define NODEPP_MEMORY_TRIM_CALLBACK ([](){ malloc_zone_pressure_relief(NULL, 0); })
    #else 
        #define NODEPP_MEMORY_TRIM_CALLBACK() /*unused*/ 
    #endif

#endif

/*────────────────────────────────────────────────────────────────────────────*/

#if NODEPP_ALLOW_ALLOCATOR==1

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { template< ulong HEAP_SIZE=NODEPP_HEAP_SIZE > class allocator_t {
protected:

    enum FLAG : uchar_8 {
         ALLOC_FLAG_NULL = 0x00,
         ALLOC_FLAG_FREE = 0x01,
         ALLOC_FLAG_USED = 0x02,
         ALLOC_FLAG_SOLO = 0x03
    };

    uchar_64 _align_( uchar_64 size ) const noexcept {
         uchar_64 ALIGN = NODEPP_ARCH_SIZE;
         uchar_64 MASK  = ALIGN - 1;
    return (size + MASK) &~ MASK; }

protected:

    struct HEAD { uchar_64 size; uchar_8* offs; };
    struct BODY { uchar_64 size; uchar_8  mode; };
    struct NODE {
        NODE* next= nullptr; NODE* prev= nullptr;
        HEAD  head; uchar_8 bffr[HEAP_SIZE];
    };
    
    /*─······································································─*/

    NODE* obj = nullptr;
    NODE* act = nullptr;

    /*─······································································─*/

    int _mov_page_( NODE* addr ) noexcept {
    if( addr && addr!=obj ){

        if( addr->prev ){ addr->prev->next=addr->next; }
        if( addr->next ){ addr->next->prev=addr->prev; }

        obj->prev=addr; addr->next=obj ; obj=addr;
    
    return 1; } return addr ? 0 : -1; }

    int _del_page_( NODE* addr ) noexcept {
        if( _mov_page_(addr)!=-1 ){
            obj = addr->next; ::free( addr ); 
        return 1; } return -1; 
    }

    int _clr_page_() noexcept { do {
        if   ( NODEPP_SHTDWN() ){ break; } 
        while( obj ){ auto x=obj->next; ::free(obj); obj=x; }
    return 1; } while(0) ; return -1; }

    int _new_page_() noexcept { do {

        NODE* addr = (NODE*) NODEPP_MEMORY_MALLOC_CALLBACK( _align_( sizeof(NODE) ) );
        if ( !addr ){ break; } if( obj ) { obj->prev = addr; }

        addr->prev= nullptr;
        addr->next= obj ; obj = addr ;
        addr->head.size = HEAP_SIZE  ;
        addr->head.offs = addr->bffr ;

        BODY* body = (BODY*)addr->head.offs;
        body->size = HEAP_SIZE-sizeof(BODY);
        body->mode = FLAG::ALLOC_FLAG_FREE ;

    return 1; } while(0); return -1; }

    /*─······································································─*/

    void* _new_mem_( uchar_64 size ) noexcept {
    if ( size == 0 ){ return nullptr; }

        uchar_64 sz = _align_    ( size );
        uchar_64 sy = sz + sizeof( BODY );
        uchar_64 sx = sy + sizeof( BODY );

    do { if ( sy >= HEAP_SIZE ) {

        uchar_8 * mem  = (uchar_8 *) NODEPP_MEMORY_MALLOC_CALLBACK(sy);
        BODY* body = (BODY*) mem;
        body->size = sz         ;
        body->mode = FLAG::ALLOC_FLAG_SOLO;

        return (void*)( mem + sizeof(BODY) );

    } else {

        NODE* x=obj; if( x == nullptr ){ break; }
        if( x->head.size < sx ){
        if( x->head.size !=sy ){ break; }}

        uchar_8 * mem  = x->head.offs;
        x->head.offs = mem + sy  ;
        x->head.size = x->head.size - sy;

        BODY* body = (BODY*) mem ;
        body->size = sz          ;
        body->mode = FLAG::ALLOC_FLAG_USED;

    if( x->head.size > 0UL ){

        BODY* body = (BODY*) x->head.offs ;
        body->mode = FLAG::ALLOC_FLAG_FREE;
        body->size = x->head.size - sizeof(BODY);

    } return (void*)( mem + sizeof(BODY) ); }} while(0);

        /*--*/ _new_page_( /**/ );
        return _new_mem_ ( size );
    
    }

    /*─······································································─*/

    int _del_mem_( void*& raw ) noexcept { do {
    if( raw == nullptr ){ break; }
        
        uchar_8 * mem = (uchar_8 *) raw - sizeof(BODY);
        BODY* body= (BODY*) mem ;

        if( body->mode == FLAG::ALLOC_FLAG_USED ||
            body->mode == FLAG::ALLOC_FLAG_FREE ){ 
            body->mode =  FLAG::ALLOC_FLAG_FREE ; 
        return 1; } 

        if( body->mode == FLAG::ALLOC_FLAG_SOLO ){
            body->mode =  FLAG::ALLOC_FLAG_FREE ; 
            NODEPP_MEMORY_FREE_CALLBACK( mem )  ; 
        return 1; } return 0; 

    } while(0); return -1; }

    /*─······································································─*/

    int _nxt_mem_( NODE* addr ) noexcept { if( addr!=nullptr ){

        uchar_8 * end = addr->bffr + HEAP_SIZE;
        uchar_8 * prv = nullptr    ;
        uchar_8 * mem = addr->bffr ; while( mem<end ){

        BODY* bd1 = (BODY*)mem ;
        uchar_8 * nxt = mem + bd1->size+ sizeof(BODY);

        if( bd1->mode == FLAG::ALLOC_FLAG_NULL ){ return 0; }
        if( bd1->mode == FLAG::ALLOC_FLAG_FREE ){
        if( prv != nullptr ){
            
            BODY* bd2 = (BODY*) prv;

        if( bd2->mode == FLAG::ALLOC_FLAG_FREE ){
            bd2->size += bd1->size+ sizeof(BODY);
        } else { prv=mem; }
        } else { prv=mem; }

            BODY* bd2 = (BODY*) prv;

            if( addr->head.size < bd2->size + sizeof(BODY) ){
                addr->head.size = bd2->size + sizeof(BODY) ;
                addr->head.offs = prv       ;
            }

        } else { prv=nullptr; } mem=nxt; }

        if( addr->head.size>=     HEAP_SIZE ){ return 1; }
        if( addr->head.size>=obj->head.size ){ return 2; }

    return 0; } return -1; }

protected:

    int _next_() noexcept { if( obj!=nullptr ){
    int b = NODEPP_MAX_BATCH_SIZE; act = act ? act : obj;

        while ( b-->0 ){ auto x=act; act=act->next; 
        switch( _nxt_mem_(x) ){ 
            case 2: _mov_page_(x); break; 
            case 1: _del_page_(x); break; 
            case 0: /*--unused--*/ break;
        } if( !act ){ break; }}
         
    return trim(); } return -1; }

public:

    allocator_t() { /*---------*/ }
   ~allocator_t() { _clr_page_(); }

    /*─······································································─*/

    int trim() noexcept { 
    #if NODEPP_ALLOW_MEMORY_TRIM == 1
        NODEPP_MEMORY_TRIM_CALLBACK(); 
    #endif 
        return 1; 
    }

    /*─······································································─*/

    void* realloc( void* ptr, uchar_32 size ) noexcept {
        if( size== 0 ) /**/ { free(ptr); return nullptr; }
        if( ptr == nullptr ){ return malloc(size); }
    void* mem=malloc(size); memmove ( mem,ptr,size ); free(ptr); return mem; }

    void* calloc( uchar_64 num, uchar_32 size ) noexcept {
    void* mem = malloc( num * size ); if( mem == nullptr ){ return nullptr; }
          memset( mem, 0x00, num * size ); return  mem;
    }

    /*─······································································─*/

    void* malloc( uchar_32 size ) noexcept { return _new_mem_ ( size ); }
    int   free  ( void* ptr )     noexcept { return _del_mem_ ( ptr  ); }
    int   next  ( /*-----*/ )     noexcept { return _next_    ( /**/ ); }

};}

namespace nodepp {
inline allocator_t<NODEPP_HEAP_SIZE>& NODEPP_ALLOC() /*---------*/ {
thread_local static allocator_t<NODEPP_HEAP_SIZE> out; return out; }}

/*────────────────────────────────────────────────────────────────────────────*/

#else

/*────────────────────────────────────────────────────────────────────────────*/

struct allocator_t {

    void* realloc( void* ptr, uint32_t size ) noexcept {
        if( size== 0 ) /**/ { free(ptr); return nullptr; }
        if( ptr == nullptr ){ return malloc(size); }
        return NODEPP_MEMORY_RELLOC_CALLBACK( ptr, size );
    }

    void* calloc( uint64_t num, uint32_t size ) noexcept {
    void* mem = malloc( num * size );
          memset( mem, 0x00, num * size );
          return mem;
    }

    /*─······································································─*/

    int trim() noexcept { 
    #if NODEPP_ALLOW_MEMORY_TRIM == 1
        NODEPP_MEMORY_TRIM_CALLBACK(); 
    #endif 
        return 1; 
    }

    /*─······································································─*/

    void* malloc( uint32_t size ) noexcept { return (void*) NODEPP_MEMORY_MALLOC_CALLBACK(size); }
    int   free  ( void* ptr )     noexcept { NODEPP_MEMORY_FREE_CALLBACK( ptr ); return 1; }
    int   next  ( /*-----*/ )     noexcept { return trim(); }

};

namespace nodepp {
inline allocator_t& NODEPP_ALLOC() /*---------*/ {
thread_local static allocator_t out; return out; }}

/*────────────────────────────────────────────────────────────────────────────*/

#endif

/*────────────────────────────────────────────────────────────────────────────*/

#if NODEPP_ALLOW_ALLOCATOR==1

void operator delete( void* ptr ) noexcept {
nodepp::NODEPP_ALLOC().free( ptr ); }

void* operator new  ( size_t size ) {
return nodepp::NODEPP_ALLOC().malloc( size ); }

/*─······································································─*/

void operator delete[]( void* ptr ) noexcept {
nodepp::NODEPP_ALLOC().free( ptr ); }

void* operator new[]  ( size_t size ) {
return nodepp::NODEPP_ALLOC().malloc( size ); }

/*─······································································─*/

#if __cplusplus >= 201402L

void operator delete  ( void* ptr, size_t ) noexcept {
nodepp::NODEPP_ALLOC().free( ptr ); }

void operator delete[]( void* ptr, size_t ) noexcept {
nodepp::NODEPP_ALLOC().free( ptr ); }

#endif
#endif

/*────────────────────────────────────────────────────────────────────────────*/

#endif

/*────────────────────────────────────────────────────────────────────────────*/