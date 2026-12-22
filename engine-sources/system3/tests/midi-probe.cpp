#include "sys/ald_midi.h"
#include "sys/simple_midi.h"
#include <cstdio>
std::string FILEIO::gamedir = ".";
void FILEIO::set_gamedir(const std::string& s) { gamedir=s; }
int main(int argc, char** argv) {
 if(argc!=2) return 1;
 FILEIO::set_gamedir(argv[1]);
 auto data=read_ald_midi(1);
 if(data.empty()) { puts("No MIDI entry 1"); return 2; }
 SimpleMidi midi;
 if(!midi.open(data,44100,0)) return 3;
 std::vector<int16_t> samples(44100*2);
 midi.render(samples.data(),44100);
 size_t nonzero=0;for(auto s:samples) nonzero+=s!=0;
 printf("MIDI %zu bytes, %zu nonzero samples\n",data.size(),nonzero);
 return !nonzero;
}
