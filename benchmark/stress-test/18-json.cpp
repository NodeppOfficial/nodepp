#include <nodepp/nodepp.h>
#include <nodepp/json.h>

using namespace nodepp;

void onMain() {

    ptr_t<string_t> list ({
        R"({"var1": { var2: hello world! }, "var2": "hello world! })" ,
        R"({"var1": [ 10, 20, 30, "hello world" ] })",
        R"({ var1 : 10,  var2 : "hello world! })",
        R"({"var1 : 10,  var2 : "hello world! })",
        R"(  var1 : 10,  var2 : "hello world! )",
        R"( "var1": 10, "var2": "hello world! )",
        R"([ 10, 20, 30, "hello world" ])",
        R"({ "var": untrue })",
        R"({
            "AD": {
                "code":"AD",
                "name":"Andorra"
            },
            "endpoint": {
                "host": "localhost",
                "port": 8001,
                "prot": "wss",
                "range": [8001, 8001]
            },
            "random": "436",
            "peer_name": "hunter917",
            "host_id": "aHVudGVyOTE3",
            "peer_id": "aHVudGVyOTE3"
        })",
        R"({ "var1": "hello world!"   var1 : 10  "var2": "hello world! )",
        R"({ "var1": "hello world!" , var1 : 10, "var2": "hello world! )",
        R"({ "var1": "hello world!"   var1 : 10, "var2": "hello world! )",
        R"({ "var1": "hello world!" } var1 : 10,  var2 : "hello world! )",
        R"({ "var1": "hello world!" }"var1": 10, "var2": "hello world!" })"
    });

    for( auto x: list ){ console::log( json::format( json::parse( x ) ) ); }

} 
