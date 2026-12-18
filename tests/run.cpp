#include "../src/main.cpp"
int main(){
    pins[4]=pins[11]=pins[12]=HIGH;
    setup();
    assert(!presenceDetectee(16) && presenceDetectee(15));
    for(clockMs=0;clockMs<=13000;clockMs+=10) {
        echo=clockMs==100?600:0;
        pins[4]=clockMs>=7000?LOW:HIGH;
        loop();
        assert(!(porteEntree.angle && porteSortie.angle));
        if(clockMs==500) assert(porteEntree.angle==90);
        if(clockMs==6200) assert(etat==SAS_OCCUPE);
        if(clockMs==7400) assert(porteSortie.angle==90);
    }
    assert(etat==ATTENTE);
}
