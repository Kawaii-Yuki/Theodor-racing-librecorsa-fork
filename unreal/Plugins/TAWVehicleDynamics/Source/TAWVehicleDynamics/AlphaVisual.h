#pragma once
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/SpotLightComponent.h"
#include "Engine/SkyLight.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Materials/MaterialInterface.h"
#include "UObject/ConstructorHelpers.h"
namespace Alpha {
using Mesh=UProceduralMeshComponent;
inline FVector World(taw::V P,double Height=0){return FVector(P.z*100,-P.x*100,Height);}
inline FLinearColor Colour(uint32 C){return FLinearColor::FromSRGBColor(FColor((C>>16)&255,(C>>8)&255,C&255));}
inline void Tint(Mesh* M,UMaterialInterface* Base,uint32 C){
 auto* Mat=UMaterialInstanceDynamic::Create(Base,M);
 Mat->SetVectorParameterValue(TEXT("Color"),Colour(C));
 M->SetMaterial(0,Mat);
}
struct Shape{
 TArray<FVector> V,N;
 TArray<int32> I;
 void Face(FVector A,FVector B,FVector C,FVector D){
   int K=V.Num();
   auto Normal=FVector::CrossProduct(B-A,D-A).GetSafeNormal();
   for(auto X:{A,B,C,D}){V.Add(X);N.Add(Normal);}
   for(int J:{0,2,1,0,3,2})I.Add(K+J);
 }
 void Box(FVector P,FVector E,FRotator R=FRotator::ZeroRotator){
   for(int Axis=0;Axis<3;Axis++)for(int S:{-1,1}){
     FVector Q[4];
     for(int J=0;J<4;J++){
       FVector X=FVector::ZeroVector;X[Axis]=S;
       X[(Axis+1)%3]=(J==1||J==2)?1:-1;X[(Axis+2)%3]=(J>=2?1:-1)*S;
       Q[J]=P+R.RotateVector(X*E);
     }
     Face(Q[0],Q[1],Q[2],Q[3]);
   }
 }
 void Beam(FVector A,FVector B,double W,double H){
   Box((A+B)*.5,FVector((B-A).Size()*.5,W,H),(B-A).Rotation());
 }
 void Band(int K,double A,double B,double Z,double T=0,double U=1){
   auto P=[&](double X,double F){return World(taw::Quay::edge(K,X)*(1-F)+taw::Quay::edge(K+1,X)*F,Z);};
   Face(P(A,T),P(B,T),P(B,U),P(A,U));
 }
 void Upload(Mesh* M){
   M->CreateMeshSection(0,V,I,N,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
 }
 Mesh* Make(AActor* Owner,UMaterialInterface* Base,uint32 C,USceneComponent* Parent=nullptr){
   auto* M=NewObject<Mesh>(Owner);
   M->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   if(!Owner->GetRootComponent())Owner->SetRootComponent(M);
   else M->SetupAttachment(Parent?Parent:Owner->GetRootComponent());
   M->RegisterComponent();Upload(M);Tint(M,Base,C);
   return M;
 }
};
inline void Venue(UWorld* W,UMaterialInterface* Base){
 using Q=taw::Quay;
 auto* Sun=W->SpawnActor<ADirectionalLight>(FVector::ZeroVector,FRotator(-38,-42,0));
 auto* Light=CastChecked<UDirectionalLightComponent>(Sun->GetLightComponent());
 Light->SetMobility(EComponentMobility::Movable);
 Light->SetAtmosphereSunLight(true);
 Light->SetIntensity(12);
 W->SpawnActor<ASkyAtmosphere>();
 auto* Sky=W->SpawnActor<ASkyLight>()->GetLightComponent();
 Sky->SetMobility(EComponentMobility::Movable);
 Sky->SetIntensity(1.3f);
 Sky->RecaptureSky();
 auto* Road=W->SpawnActor<AActor>();
 Shape Grass,Trees,Shade,Bark,Far,Asphalt,White,Red,Gravel,Metal,Dark,Blue,Glass,Plaster,Yellow;
 Grass.Box({0,0,-55},{180000,180000,50});
 for(int K=0;K<9;K++){
   Asphalt.Band(K,-9,9,0);
   for(int S:{-1,1}){
     White.Band(K,S*8.75-.09,S*8.75+.09,2);
     Gravel.Band(K,S>0?14:-16,S>0?16:-14,0);
     Dark.Band(K,S>0?10:-12,S>0?12:-10,0);
     for(int J=0;J<36;J++){
       (J%2?White:Red).Band(K,S>0?9:-10,S>0?10:-9,2,J/36.,(J+1)/36.);
       if(J%3==0)White.Band(K,S*5-.05,S*5+.05,1,J/36.,(J+.7)/36.);
     }
     auto A=World(Q::edge(K,S*16.15),45),B=World(Q::edge(K+1,S*16.15),45);
     Metal.Beam(A,B,15,45);
     auto Rail=B-A;
     for(int J=0;J<30;J++){
       auto Start=A+Rail*(J/30.),End=A+Rail*((J+1)/30.);
       (J%6<4?Blue:White).Beam(Start+FVector(0,0,34),End+FVector(0,0,34),17,9);
       if(J%3==0)Yellow.Box(Start+FVector(0,0,55),{8,8,13});
     }
     for(int J=0;J<12;J++){
       auto P=FMath::Lerp(A,B,J/12.);
       Dark.Box(P,{10,10,72});
       if(J%4==0){
         Metal.Box(P+FVector(0,0,365),{7,7,365});
         White.Box(P+FVector(0,0,735),{72,24,8});
       }
       if(S==-1 && J%3==0){
         auto H=P+World(Q::normal(K)*-14,-45);
         double Size=450+110*((K*13+J)%8);
         Plaster.Box(H+FVector(0,0,Size),{710,640,Size});
         for(int L=200;L<2*Size;L+=310)
             Glass.Box(H+FVector(0,0,L),{716,646,65});
         Blue.Box(H+FVector(0,0,Size*2),{730,660,26});
       }
     }
   }
 }
 for(int I=0;I<24;I++)for(int J=0;J<2;J++)
    ((I+J)%2?White:Dark).Box({J*65.,I*70.-805,2},{32.5,35,1});
 for(int I=1;I<=7;I++){
    double Y=I%2?270:-270;
    White.Box({-I*690.,Y,2},{6,115,1});
    for(int S:{-1,1})White.Box({-I*690.-60,Y+S*115,2},{60,5,1});
 }
 for(int S:{-1,1})Metal.Box({0,S*1120.,335},{35,35,335});
 Blue.Box({0,0,660},{45,1160,100});
 for(int S:{-1,1})for(int I=0;I<4;I++)Yellow.Box({0,S*(650.+I*100),660},{48,24,82},FRotator(0,0,26));
 // The harbour skyline, cranes, fencing and stands remain behind the rail.
 FRandomStream Rand(490);
 for(int I=0;I<125;I++){
   double A=I*2.*PI/125;
   FVector Radial(std::cos(A),std::sin(A),0);
   auto P=FVector(1600,9200,0)+Radial*Rand.FRandRange(26000,54000);
   double Height=Rand.FRandRange(650,4200);
   Far.Box(P+FVector(0,0,Height),{1770,1680,Height});
   if(I%7==1){
     auto Root=FVector(1600,9200,0)+Radial*23700;
     Yellow.Box(Root+FVector(0,0,2600),{68,68,2600});
     Yellow.Box(Root+FVector(0,0,4800),{340,125,125});
     Red.Box(Root+FVector(800,0,5300),{1900,55,68});
     Metal.Beam(Root+FVector(0,0,5900),Root+FVector(2550,0,5300),18,18);
     Yellow.Box(Root+FVector(0,0,5550),{45,45,350});
     Metal.Box(Root+FVector(2360,0,4300),{9,9,1000});
   }
 }
 for(int K=0;K<9;K++)for(int J=0;J<32;J++){
   auto A=World(Q::edge(K,22)),B=World(Q::edge(K+1,22));
   auto P=FMath::Lerp(A,B,J/32.)+World(Q::normal(K)*Rand.FRandRange(0,7));
   if(taw::Circuit::distance({-P.Y/100,0,P.X/100})<19)continue;
   double H=Rand.FRandRange(360,1050);
   Bark.Box(P+FVector(0,0,H*.3),{16,16,H*.3});
   for(int Layer=0;Layer<3;Layer++)for(int Side=0;Side<7;Side++){
     auto RingPoint=[&](int N,double Radius,double Z){
        double Angle=N*2*PI/7;
        return P+FVector(Radius*std::cos(Angle),Radius*std::sin(Angle),Z)*H;
     };
     double Radius=.26-.045*Layer,Z=.22+.2*Layer;
     (J%3?Shade:Trees).Face(RingPoint(Side,Radius,Z),RingPoint(Side+1,Radius,Z),
         RingPoint(Side+1,.012,Z+.46),RingPoint(Side,.012,Z+.46));
   }
 }
 Trees.Make(Road,Base,0x416b42);Shade.Make(Road,Base,0x204b39);
 Bark.Make(Road,Base,0x533534);Far.Make(Road,Base,0x8798ae);
 Grass.Make(Road,Base,0x638849);Asphalt.Make(Road,Base,0x303438);
 White.Make(Road,Base,0xf7f6ed);Red.Make(Road,Base,0xe12e35);Gravel.Make(Road,Base,0xb59973);
 Metal.Make(Road,Base,0xa0acb6);Dark.Make(Road,Base,0x242b34);Blue.Make(Road,Base,0x135184);
 Glass.Make(Road,Base,0x25506b);Plaster.Make(Road,Base,0xcbd3d6);Yellow.Make(Road,Base,0xffc223);
}
inline void Coupe(ATAWCar* Car){
 auto* Base=Car->Paint.Get();
 Shape Shell,Trim,Glass,Rubber,Rim,Stop,Front,Back,Lenses,Badge,Seat;
 // Longitudinal sections: centre, half breadth, shoulder and deck.
 struct Section{double X,Y,Z,H;};
 Section Rows[]={{-212,73,9,16},{-194,86,21,26},{-143,88,26,29},{-78,85,19,26},{52,84,17,23},{130,88,23,25},{190,81,9,14},{212,70,1,6}};
 auto Ring=[](Section S,int J){
   double Y[]={-.78,-1,-1,-.91,-.65,0,.65,.91,1,1,.78};
   double Z[]={-31,-23,S.Z-8,S.Z,S.H,S.H+2,S.H,S.Z,S.Z-8,-23,-31};
   return FVector(S.X,S.Y*Y[J],Z[J]);
 };
 for(int J=0;J<10;J++){
   for(int I=0;I<7;I++){
     auto A=Rows[I],B=Rows[I+1];
     if((J==1||J==8)&&(I==1||I==2||I==4||I==5))continue;
     Shell.Face(Ring(A,J),Ring(B,J),Ring(B,J+1),Ring(A,J+1));
   }
 }
 for(int I:{0,7})for(int J=0;J<5;J++){
   auto S=Rows[I];
   auto A=Ring(S,J),B=Ring(S,J+1),C=Ring(S,9-J),D=Ring(S,10-J);
   if(!I)Shell.Face(A,B,C,D);else Shell.Face(D,C,B,A);
 }
 // Fastback roof, pillars and rear windscreen. Front opening for cockpit visibility.
 Shell.Box({-26,0,73},{46,58,3});
 Glass.Face({-139,70,30},{-139,-70,30},{-72,-58,73},{-72,58,73});
 for(int S:{-1,1}){
   Shell.Beam({-140,70.*S,26},{-70,58.*S,73},6,5);
   Shell.Beam({84,72.*S,22},{18,58.*S,73},4,4);
   Shell.Beam({-60,75.*S,16},{-50,58.*S,73},5,5);
   Trim.Box({-8,84.*S,-26},{82,5,5});
   Trim.Box({41,91.*S,33},{9,9,4});
   for(int X:{-130,130}){
     for(int J=0;J<18;J++){
       auto Arc=[&](int K,double R){double A=PI*K/18;return FVector(X+R*std::cos(A),S*88.,-16+R*std::sin(A));};
       Shell.Beam(Arc(J,37),Arc(J+1,37),3,3);
     }
   }
   Lenses.Box({-216,S*46.,8},{1,23,4});
   Lenses.Box({-216,S*57.,1},{1,12,1.1});
   Stop.Box({-218,S*46.,8},{1,22,2.2});
   Trim.Box({-212,S*60.,-9},{3,10,5});
   Badge.Box({-219,S*49.,-22},{3,9,4});
   Trim.Box({-221,S*49.,-22},{2,7,3});
   Seat.Box({-53,35.*S,33},{8,22,27},FRotator(-12,0,0));
   Seat.Box({-57,35.*S,60},{7,13,9});
   Back.Box({-214,S*24.,-3},{2,7,3});
   Front.Box({208,S*52.,3},{6,18,4});
   Trim.Box({-213,S*49.,-23},{5,11,6});
   Trim.Box({-168,S*59.,30},{4,4,10});
 }
 Trim.Box({-213,0,6},{2,70,9});
 Trim.Box({-214,0,-11},{2,22,7});
 Badge.Box({-217,0,-11},{1,17,4});
 Trim.Box({-219,0,-11},{1,14,2});
 for(int I=-2;I<=2;I++)Badge.Box({-217,I*4.,7},{1,1,3},FRotator(0,0,25));
 for(int I=-3;I<=3;I++)Trim.Box({-207,I*10.,-28},{10,1,5});
 for(int I=0;I<24;I++){
   auto RimPoint=[](int J){return FVector(15,-33+16*std::cos(J*PI/12),34+16*std::sin(J*PI/12));};
   Trim.Beam(RimPoint(I),RimPoint(I+1),2,2);
 }
 Trim.Box({15,-33,34},{3,8,5});
 Trim.Box({-169,0,42},{12,86,3});
 Trim.Box({-211,0,-30},{7,77,4});
 Trim.Box({211,0,-14},{4,53,8});
 Trim.Box({209,0,-30},{9,78,3});
 Trim.Box({43,0,30},{16,71,6});
 for(int J=0;J<32;J++){
   auto Circle=[](double K,double R,double Y){return FVector(R*std::cos(K*PI/16),Y,R*std::sin(K*PI/16));};
   Rubber.Face(Circle(J,32,-12),Circle(J,32,12),Circle(J+1,32,12),Circle(J+1,32,-12));
   for(int S:{-1,1}){
     double A=J+(S>0),B=J+(S<0);
     Rubber.Face(Circle(A,32,S*12),Circle(B,32,S*12),Circle(B,22,S*12),Circle(A,22,S*12));
     Rim.Beam(Circle(J,21,S*12),Circle(J+1,21,S*12),1.4,1.4);
     if(J%4==0)Rim.Beam(Circle(J,0,S*12),Circle(J,21,S*12),2,2);
   }
 }
 Car->BodyMesh=Shell.Make(Car,Base,0xf25421);
 Trim.Make(Car,Base,0x10171d,Car->BodyMesh);
 Glass.Make(Car,Base,0x183346,Car->BodyMesh);
 Lenses.Make(Car,Base,0xc00917,Car->BodyMesh);
 Badge.Make(Car,Base,0xb3c0ce,Car->BodyMesh);
 Seat.Make(Car,Base,0x20242b,Car->BodyMesh);
 Car->Tail=Stop.Make(Car,Base,0xff4322,Car->BodyMesh);
 Car->Head=Front.Make(Car,Base,0xf0f7ff,Car->BodyMesh);
 Car->Reverse=Back.Make(Car,Base,0xe7eef1,Car->BodyMesh);
 for(int I=0;I<4;I++){
   auto* M=Rubber.Make(Car,Base,0x111318);
   Rim.Make(Car,Base,0xc4ced7,M);
   M->SetRelativeLocation({I<2?130.:-130.,I%2?80.:-80.,-16});
   Car->Wheels.Add(M);
 }
 auto* Lamp=NewObject<USpotLightComponent>(Car);
 Lamp->SetupAttachment(Car->GetRootComponent());Lamp->RegisterComponent();
 Lamp->SetRelativeLocation({218,0,12});Lamp->SetIntensity(80000);Lamp->SetAttenuationRadius(4200);
 Car->Lamp=Lamp;
}
}