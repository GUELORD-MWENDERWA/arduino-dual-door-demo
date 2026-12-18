#pragma once
#include <cassert>
#include <cmath>
#include <cstdio>
#include <iostream>
#include <string>
using byte=unsigned char;
constexpr int HIGH=1,LOW=0,OUTPUT=1,INPUT=0,INPUT_PULLUP=2,FALLING=3;
unsigned long clockMs=0;
unsigned long millis(){return clockMs;}
void delay(int n){clockMs+=n;}
void pinMode(int,int){}
int pins[20]={};
void digitalWrite(int i,int v){pins[i]=v;}
int digitalRead(int i){return pins[i];}

struct Servo {
    int angle=0;
    void attach(int){}
    void write(int v){angle=v;}
};
struct {
    void begin(int){}
    void println(const char* s){std::cout<<clockMs<<" "<<s<<"\n";}
} Serial;
void delayMicroseconds(int){}
unsigned long echo=0;
unsigned long pulseIn(int,int,int){return echo;}
void tone(int,int){}
void noTone(int){}
