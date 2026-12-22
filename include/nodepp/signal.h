/*
 * Copyright 2023 The Nodepp Project Authors. All Rights Reserved.
 *
 * Licensed under the MIT (the "License").  You may not use
 * this file except in compliance with the License.  You can obtain a copy
 * in the file LICENSE in the source distribution or at
 * https://github.com/NodeppOfficial/nodepp/blob/main/LICENSE
 */

/*────────────────────────────────────────────────────────────────────────────*/

#ifndef NODEPP_H_SIGNAL
#define NODEPP_H_SIGNAL

/*────────────────────────────────────────────────────────────────────────────*/

#include <csignal>
#include "event.h"

/*────────────────────────────────────────────────────────────────────────────*/

namespace nodepp { namespace process { namespace signal {

    inline void start() {
        ::signal( SIGFPE,  []( int /*unused*/ ){ conio::error("SIGFPE: " ); console::log("Floating Point Exception"); NODEPP_SHTDWN()=true; ::exit(1); });
        ::signal( SIGSEGV, []( int /*unused*/ ){ conio::error("SIGSEGV: "); console::log("Segmentation Violation");   NODEPP_SHTDWN()=true; ::exit(1); });
        ::signal( SIGILL,  []( int /*unused*/ ){ conio::error("SIGILL: " ); console::log("Illegal Instruction");      NODEPP_SHTDWN()=true; ::exit(1); });
        ::signal( SIGTERM, []( int /*unused*/ ){ conio::error("SIGTERM: "); console::log("Process Terminated");       NODEPP_SHTDWN()=true; ::exit(1); });
        ::signal( SIGINT,  []( int /*unused*/ ){ conio::error("SIGINT: " ); console::log("Signal Interrupt");         NODEPP_SHTDWN()=true; ::exit(1); });
    #ifdef SIGPIPE
        ::signal( SIGPIPE, []( int /*unused*/ ){ conio::error("SIGPIPE: "); console::log("Broked Pipeline");          NODEPP_SHTDWN()=true; ::exit(1); });
        ::signal( SIGKILL, []( int /*unused*/ ){ conio::error("SIGKILL: "); console::log("Process Killed");           NODEPP_SHTDWN()=true; ::exit(1); });
    #endif
    //  ::signal( SIGPIPE, []( int /*unused*/ ){ conio::error("SIGPIPE: "); console::log("Broken Pipe");              NODEPP_SHTDWN()=true; ::exit(1); });
        ::signal( SIGABRT, []( int /*unused*/ ){ conio::error("SIGABRT: "); console::log("Process Abort");            NODEPP_SHTDWN()=true; ::exit(1); });
    #ifdef SIGPIPE
        ::signal( SIGPIPE, SIG_IGN );
    #endif

    }

    inline void unignore( int signal ){ ::signal( signal, SIG_DFL ); }
    inline void   ignore( int signal ){ ::signal( signal, SIG_IGN ); }
	inline void     emit( int signal ){ ::raise ( signal  /*---*/ ); }

}}}

/*────────────────────────────────────────────────────────────────────────────*/

#endif

/*────────────────────────────────────────────────────────────────────────────*/