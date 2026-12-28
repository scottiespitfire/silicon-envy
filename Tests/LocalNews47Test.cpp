#include "../Source/Vectra/LocalNewsSchedule47.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

int main()
{
    using namespace Vectra::LocalNews;
    auto Voice=[](int Edition,int Market,FNewsFacts47 Facts={}){
        return DeskVoice47(12.+72.*Edition,72.,Market,Facts);
    };
    for(int Market:{83,84,85,86})
    {
        assert(Voice(0,Market)==Market);
        assert(Voice(1,Market)==0 && Voice(2,Market)==0);
        assert(Voice(3,Market)==87 && Voice(8,Market)==88);
        assert(Voice(4,Market)==84);
        for(int I=0;I<120;++I) assert(Voice(I,Market)<89);
    }
    const FNewsFacts47 Approved{12.1,12.1};
    assert(Voice(0,83,Approved)==83);
    assert(Voice(1,83,Approved)==89);
    assert(Voice(2,83,Approved)==90);
    assert(Voice(5,83,Approved)==89);
    assert(Voice(6,83,Approved)==0);
    assert(Voice(2,84,{-1.,12.1})==90);
    assert(Voice(0,83,{12.,-1.})==89);
    std::puts("Local news schedule passed");
}
