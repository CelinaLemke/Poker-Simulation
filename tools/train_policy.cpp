// Offline model generation; no runtime dependency on Excel or Python.
#include "../Bots/PolicyFeatures.h"
#include <array>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <sstream>
#include <stdexcept>
struct Counts { std::array<int,3> n{}; std::vector<double> sizes; };
std::vector<std::string> split(const std::string& s,char sep) {
    std::istringstream is(s); std::vector<std::string> out; std::string a;
    if(s!="-") while(std::getline(is,a,sep)) out.push_back(a);
    return out;
}
int main(int argc,char** argv) {
    if(argc!=4) return 1;
    std::ifstream in(argv[1]), folds(argv[2]); std::ofstream out(argv[3]);
    if(!in || !folds || !out) throw std::runtime_error("File missing");
    std::map<std::string,Counts> model;
    std::string pos,hole,board; int street,r,multi,ip,action; double odds,size;
    int n=0;
    while(in>>pos>>street>>r>>odds>>multi>>ip>>hole>>board>>action>>size) {
        Player p; p.cards=split(hole,','); auto b=split(board,',');
        ActionContext a{}; std::vector<PublicPlayer> opp;
        BotContext c{p,a,b,opp,0,street,0,100,6};
        int pr=policy::price(odds);
        auto keys=street==0 ? policy::preKeys(pos,strategy::handCode(p.cards),r,pr)
                           : policy::postKeys(street,policy::strength(c),r,pr,multi,ip);
        for(const auto& k:keys) { auto& v=model[k]; ++v.n.at(action); if(action==2) v.sizes.push_back(size); }
        ++n;
    }
    out<<"// Generated from pluribus_results.xlsx; see tools/. Do not hand edit.\n#pragma once\n#include <unordered_map>\n#include <string>\n#include <sstream>\nnamespace policy {\nstruct Counts { int fold, passive, raise; double q25, q50, q75; };\ninline const std::unordered_map<std::string,Counts> data = [] {\nstd::unordered_map<std::string,Counts> m; std::istringstream in(R\"MODEL(\n";
    out<<std::setprecision(7);
    for(auto& kv:model) {
        auto& v=kv.second; std::sort(v.sizes.begin(),v.sizes.end());
        auto q=[&](double f){return v.sizes.empty()?0.6:v.sizes[size_t(f*(v.sizes.size()-1))];};
        out<<kv.first<<' '<<v.n[0]<<' '<<v.n[1]<<' '<<v.n[2]<<' '<<q(.25)<<' '<<q(.5)<<' '<<q(.75)<<'\n';
    }
    out<<")MODEL\"); std::string k; Counts c{}; while(in>>k>>c.fold>>c.passive>>c.raise>>c.q25>>c.q50>>c.q75) m.emplace(k,c); return m; }();\ninline const std::unordered_map<std::string,double> foldMatrix = [] {\nstd::unordered_map<std::string,double> m; std::istringstream in(R\"MODEL(\n";
    std::string hand; double freq;
    while(folds>>pos>>hand>>freq) out<<pos<<"|"<<hand<<' '<<freq<<'\n';
    out<<")MODEL\"); std::string k; double v; while(in>>k>>v) m.emplace(k,v); return m; }();\n}\n";
    std::cerr<<n<<" decisions, "<<model.size()<<" buckets\n";
}
