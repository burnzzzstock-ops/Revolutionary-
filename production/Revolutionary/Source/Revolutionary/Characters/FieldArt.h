#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace rev::cast::field {
// Dimensions are metres. Round parts are cylinders along local Z.
// Keep the cache, barricades and the surgeon's tent in the same local frame.
enum class Form { Box,Round,Oval,Cone };
struct Part {
    Form shape;
    std::uint32_t tint;
    double x,y,z,w,d,h,pitch=0.,yaw=0.,roll=0.;
};
constexpr auto Box=Form::Box,Round=Form::Round,Oval=Form::Oval;
constexpr std::uint32_t Iron=0x413d37, Hide=0x673e27, Brass=0xb68d4a, Canvas=0xe1d5b6;
inline int dye(int id) {
    // Local men keep a distinct waistcoat when the rest of the party changes.
    constexpr int palette[]={10,6,13,7,9,11,3,8,12};
    return palette[static_cast<unsigned>(id)%9u];
}

// Six fixed material slots. Powder jets forward first, then unburnt
// grains fall while the separated wisps climb. All ages follow shot ticks.
template<class Emit> void powder(Emit emit,int ticks,int duration,int key) {
    const double age=std::clamp(1.-double(ticks)/duration,0.,1.);
    const double drift=std::sin(key*2.41);
    const bool lit=ticks>0 && age<.205;
    emit(Part{Form::Cone,0xffe5aa,.167,.0,.0,.081,.057,.364,-90.},lit);
    emit(Part{Oval,0xf4a64f,.316,drift*.045,.037,.246,.018,.027,10.},lit);
    emit(Part{Oval,0xe29544,.25+.734*age,-.042-.05*age,-.04-.127*age*age,
        .135,.014,.011,-9.},ticks>0 && age<.48);
    const double size=(.058+.235*age)*(age>.69?.63:1.);
    for(int i=0;i<3;++i) {
        const double wind=age*(.148+drift*.08);
        const double puff=size*(1.-.157*i);
        const double separation=(i-1)*(.05+.37*age);
        emit(Part{Oval,i==0?0xc9c6bbu:i==1?0xd8d6cdu:0xb7b6b0u,
            .186+.755*age+separation,wind+drift*separation*.762,
            .024+age*(i==1?.529:.242)+.045*i,puff*1.68,puff*.848,puff,13.+16.*i},
            ticks>0 && (age>.06 || i==0));
    }
}

template<class Emit> void chest(Emit emit,double x,double y,bool blanket) {
    // Four pine courses, blackened iron hoops and the King's broad arrow.
    constexpr std::uint32_t pine[]={0x88613d,0x97683e,0xa87548,0x93633c};
    for(int i=0;i<4;++i)emit(Part{Box,pine[i],x,y,.082+i*.132,.946,.568,.128});
    emit(Part{Box,0xb58755,x,y,.582,.975,.598,.078});
    for(double side:{-1.,1.}) {
        emit(Part{Box,Iron,x+side*.329,y,.326,.051,.612,.616});
        emit(Part{Box,Iron,x,y+side*.301,.48,.105,.022,.225});
        emit(Part{Box,Brass,x,y+side*.320,.427,.074,.025,.068});
        emit(Part{Box,Hide,x+side*.482,y,.318,.035,.25,.061});
        emit(Part{Box,0x492c1d,x,y+side*.286,.214,.019,.008,.176});
        for(double sign:{-1.,1.})
            emit(Part{Box,0x492c1d,x+sign*.052,y+side*.286,.262,.157,.008,.023,-sign*38.});
    }
    if(blanket) {
        emit(Part{Round,0xb8b69f,x,y,.75,.24,.24,.837,90.});
        for(double side:{-1.,1.}) {
            emit(Part{Round,Hide,x+side*.252,y,.75,.256,.256,.042,90.});
            emit(Part{Round,0x888870,x+side*.42,y,.75,.162,.162,.018,90.});
        }
    } else {
        emit(Part{Oval,0xbc9651,x,y,.67,.87,.53,.131});
        for(int i=0;i<11;++i)
            emit(Part{Box,i%2?0xc8a158u:0xe0bd79u,x+.072*(i-5),y,.702,.021,.583,.018,0.,(i*37)%63-31.});
        emit(Part{Box,0x827960,x,y,.811,.574,.404,.182,0.,-8.});
        emit(Part{Box,Canvas,x,y,.817,.068,.415,.191,0.,-8.});
    }
}

template<class Emit> void cache(Emit emit,int grade,bool field) {
    if(grade<=0)return;
    const double y=field?-1.:0.;
    chest(emit,grade==1?0.:-.556,y,true);
    if(grade>1)chest(emit,.555,y+.061,false);
    if(!field)return;
    for(double side:{-1.,1.}) {
        // Protected area ends at the inside of the two banks of split logs.
        const double x=side*2.62;
        for(int i=0;i<3;++i) {
            const double length=2.84-.085*i;
            const double stagger=(i-1)*.066*side;
            const double z=.115+.226*i;
            emit(Part{Round,i==1?0x674b35u:0x594334u,x,stagger,z,.255,.255,length,0.,0.,90.});
            for(double end:{-1.,1.}) {
                emit(Part{Round,0xad8657,x,stagger+end*length*.5,z,.218,.218,.014,0.,0.,90.});
            }
        }
        for(double end:{-1.,1.})for(double edge:{-1.,1.}) {
            const double at=x+edge*.159;
            emit(Part{Round,0x795438,at,end*.95,.427,.082,.082,.892});
            emit(Part{Round,0xaf9563,at,end*.95,.715,.103,.103,.076});
        }
    }
}

template<class Emit> void clinic(Emit emit) {
    // Open front to the road, canvas ridge, stitched eaves and two camp beds.
    for(double side:{-1.,1.}) {
        emit(Part{Round,Hide,0.,side*1.36,1.405,.094,.094,2.84});
        emit(Part{Box,side<0?0xd2c5a6u:Canvas,side*.974,0.,2.24,2.245,3.2,.055,-side*28.});
        emit(Part{Box,0xada082,side*1.96,0.,1.63,.034,3.2,.21});
        for(double end:{-1.,1.}) {
            emit(Part{Round,Hide,side*1.91,end*1.406,.868,.073,.073,1.755});
            emit(Part{Box,0x7b5e40,side*.987,end*1.443,2.164,2.18,.063,.068,-side*28.});
            for(double leg:{-1.,1.})
                emit(Part{Box,Hide,side*1.18+leg*.32,end*.89,.239,.069,.072,.456});
        }
        emit(Part{Box,0x91704a,side*1.18,0.,.48,.796,2.051,.092});
        emit(Part{Box,Canvas,side*1.18,0.,.582,.775,2.018,.128});
        emit(Part{Box,0x5c6d64,side*1.18,-.361,.689,.807,1.232,.125});
        emit(Part{Oval,0xf6edd6,side*1.18,.74,.746,.656,.464,.237});
    }
    emit(Part{Box,0xbaa987,0.,1.435,.878,3.76,.055,1.755});
    emit(Part{Round,0x6f4a31,0.,0.,2.733,.109,.109,3.27,0.,0.,90.});
    emit(Part{Box,0x886342,0.,.875,.326,.748,.559,.648});
    for(double x:{-.234,0.,.216})
        emit(Part{Round,Canvas,x,.802,.765,.157,.157,.226});
    emit(Part{Round,Hide,0.,-1.36,3.267,.063,.063,1.198});
    emit(Part{Oval,Brass,0.,-1.36,3.869,.10,.10,.14});
    for(int i=0;i<5;++i) {
        const double x=.096+i*.183;
        const double offset=.034*std::sin(i*1.57);
        emit(Part{Box,i==0?0x395b4cu:0xf0ead5u,x,-1.36+offset,3.546,.195,.019,.49-.038*i,0.,10.*std::cos(i*1.57)});
    }
}
} // namespace rev::cast::field
