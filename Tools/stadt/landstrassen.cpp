// Schreibt landstrassen.json neu. Noetig, wenn sich in CallowayRing.cpp Landstrassen oder Zubringer aendern. Danach Tools/stadt_bauen.py.
// g++ -std=c++20 -ISource/TheCalloway/Core Tools/stadt/landstrassen.cpp Source/TheCalloway/Core/*.cpp -o ls && ./ls > Tools/stadt/landstrassen.json
#include "CallowayNetz.h"
#include "CallowayRing.h"
#include <cstdio>
using namespace calloway;
int main(){ fprintf(stderr,"%zu Haeuser\n",netz::Haeuser().size()); printf("["); bool e=true; for(size_t b=2;b<ring::Bahnen().size();++b){auto&B=ring::Bahnen()[b]; if(B.Art!=ring::EBahn::Land&&B.Art!=ring::EBahn::Zubringer) continue; double h=0; for(auto&X:B.P) h=std::max<double>(h,std::max(X.L,X.Re)); fprintf(stderr,"%s %.1f %zu\n",B.Name.c_str(),h,B.P.size()); printf("%s[%.1f,[",e?"":",\n",h); e=false; float L=-99; bool f=true; for(size_t i=0;i<B.P.size();++i) if(i+1==B.P.size()||B.P[i].S-L>8){L=B.P[i].S; printf("%s[%.1f,%.1f]",f?"":",",(double)B.P[i].M.X,(double)B.P[i].M.Y); f=false;} printf("]]"); } printf("]\n"); }
