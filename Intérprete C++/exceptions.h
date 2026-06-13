#ifndef EXCEPTIONS_H
#define EXCEPTIONS_H
#include <exception>
#include <iostream>
#include "metadatos.h"
#include "salidas.h"
#include "recursos.h"
#include "exceptions.h"
#include "settings.h"

class MyException {
public:
    const char* what(char*) {
        std::cout<<"My custom exception occurred";
    }
    MyException(char* a) {
        what(a);
    };
};

#endif
