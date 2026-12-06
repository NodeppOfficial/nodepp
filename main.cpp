#include <nodepp/nodepp.h>

using namespace nodepp;

void onMain(){

    console::log( regex::match( "hello world!", "a|b||||||.", true ) );

}