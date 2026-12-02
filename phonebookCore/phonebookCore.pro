TEMPLATE = app
CONFIG += console c++17
CONFIG -= app_bundle
CONFIG -= qt

SOURCES += \
        contact.cpp \
        filestorage.cpp \
        main.cpp \
        validator.cpp

HEADERS += \
    IContactStorage.h \
    contact.h \
    filestorage.h \
    validator.h
