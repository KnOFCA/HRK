#pragma once
// Include once per test executable.
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <new>
std::atomic<uint64_t> allocationCount{0};
void* operator new(std::size_t n){if(void* p=std::malloc(n?n:1)){++allocationCount;return p;}throw std::bad_alloc();}
void operator delete(void* p) noexcept{std::free(p);}
void* operator new[](std::size_t n){return ::operator new(n);}
void operator delete[](void* p) noexcept{std::free(p);}
void operator delete(void* p,std::size_t) noexcept{std::free(p);}
void operator delete[](void* p,std::size_t) noexcept{std::free(p);}
// libstdc++ stable_sort obtains scratch storage through nothrow new. Keep that
// path in the same malloc/free allocation family as the counting replacements.
void* operator new(std::size_t n,const std::nothrow_t&) noexcept{try{return ::operator new(n);}catch(...){return nullptr;}}
void* operator new[](std::size_t n,const std::nothrow_t&) noexcept{try{return ::operator new[](n);}catch(...){return nullptr;}}
void operator delete(void* p,const std::nothrow_t&) noexcept{::operator delete(p);}
void operator delete[](void* p,const std::nothrow_t&) noexcept{::operator delete[](p);}
