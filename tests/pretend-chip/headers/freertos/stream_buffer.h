#pragma once
#include <deque>
#include <cstddef>
#include "FreeRTOS.h"
struct FakeStream{std::deque<char> q;size_t size;};typedef FakeStream* StreamBufferHandle_t;
inline StreamBufferHandle_t xStreamBufferCreate(size_t n,size_t){return new FakeStream{{},n};}
inline size_t xStreamBufferSpacesAvailable(StreamBufferHandle_t b){return b->size-b->q.size();}
inline size_t xStreamBufferSend(StreamBufferHandle_t b,const void*d,size_t n,int){auto c=(const char*)d;size_t i=0;for(;i<n&&b->q.size()<b->size;i++)b->q.push_back(c[i]);return i;}
inline size_t xStreamBufferReceive(StreamBufferHandle_t b,void*d,size_t n,int){auto c=(char*)d;size_t i=0;for(;i<n&&!b->q.empty();i++){c[i]=b->q.front();b->q.pop_front();}return i;}
