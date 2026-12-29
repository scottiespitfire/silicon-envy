// Included by AfterHoursPhoto.h inside Vectra::AfterHours.
// A dedicated optical view. Only the clean 1280 x 720 exposure enters the album.
struct FObservatory
{
    static constexpr double Points[2][8][2]={
        {{-170,-50},{-44,-193},{117,-78},{-6,46},{-170,-50},{-6,46},{75,131},{206,191}},
        {{-279,-97},{-84,-33},{-47,111},{105,111},{83,-32},{258,-119},{-279,-97},{-84,-33}}};
    bool Active=false,Guides=true,Trail=false,Valid=false;
    int32 Target=0,Zoom=1;
    FVector2D Offset{0.,0.};
    double Last=0.;
    static bool Dark(const FInWorldTime& T) {return T.Hour>=21. || T.Hour<5.;}
    static const TCHAR* Name(int32 I)
    {
        static const TCHAR* const Names[]={TEXT("Moon"),TEXT("Orison"),TEXT("Vela B"),TEXT("The Kite"),TEXT("The Anvil")};
        return Names[I];
    }
    void Begin(const FInWorldTime& T)
    {
        *this=FObservatory{};
        Active=true;
        Target=LocalNews::Meteors(T) ? 3 : 0;
    }
    float Power() const {return Zoom==0 ? .65f : Zoom==1 ? 1.f : Zoom==2 ? 1.64f : 2.54f;}
    void Aim(APlayerController* PC,double Clock,const Vectra::FWorkshopBindings& Bindings)
    {
        const auto Press=[&](FKey K){return PC->WasInputKeyJustPressed(K);};
        if(Press(Bindings.Photo(EKeys::G))) Guides=!Guides;
        int32 Next=Target;
        const FKey Keys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four,EKeys::Five};
        for(int I=0;I<5;++I) if(Press(Keys[I])) Next=I;
        if(Press(EKeys::Tab)) Next=(Target+1)%5;
        if(Next!=Target || Press(EKeys::Home)) { Target=Next; Offset=FVector2D::ZeroVector; }
        Zoom=FMath::Clamp(Zoom+int(Press(Bindings.Pointer(EKeys::MouseScrollUp))||Press(Bindings.Photo(EKeys::Equals)))-
            int(Press(Bindings.Pointer(EKeys::MouseScrollDown))||Press(Bindings.Photo(EKeys::Hyphen))),0,3);
        const double Step=FMath::Clamp(Clock-Last,0.,.05)*255./Power();
        Last=Clock;
        float DX=0.f,DY=0.f;
        if(PC->IsInputKeyDown(Bindings.Pointer(EKeys::RightMouseButton)))
        {
            PC->GetInputMouseDelta(DX,DY);
            if(Bindings.bInvertX) DX=-DX;
            if(Bindings.bInvertY) DY=-DY;
        }
        Offset.X=FMath::Clamp(Offset.X+Step*(int(PC->IsInputKeyDown(Bindings.Photo(EKeys::Left)))-int(PC->IsInputKeyDown(Bindings.Photo(EKeys::Right))))+DX/Power(),-530.,530.);
        Offset.Y=FMath::Clamp(Offset.Y+Step*(int(PC->IsInputKeyDown(EKeys::Up))-int(PC->IsInputKeyDown(EKeys::Down)))-DY/Power(),-305.,305.);
    }

    // All sky geometry shares one canvas submission. Redraw on input or at
    // the camera refresh rate during a shower. No extra scene capture.
    struct FField
    {
        TArray<FCanvasUVTri> Mesh;
        void Tri(FVector2D A,FVector2D B,FVector2D C,FLinearColor CA,FLinearColor CB,FLinearColor CC)
        {
            auto& Face=Mesh.AddDefaulted_GetRef();
            Face.V0_Pos=A; Face.V1_Pos=B; Face.V2_Pos=C;
            Face.V0_Color=CA; Face.V1_Color=CB; Face.V2_Color=CC;
        }
        void Disc(FVector2D P,double X,double Y,const FLinearColor& A,const FLinearColor& B,int N=16)
        {
            FVector2D U=P+FVector2D(X,0.);
            for(int I=1;I<=N;++I)
            {
                const double T=I*2.*UE_DOUBLE_PI/N;
                const FVector2D V=P+FVector2D(X*FMath::Cos(T),Y*FMath::Sin(T));
                Tri(P,U,V,A,B,B);
                U=V;
            }
        }
        void Beam(FVector2D A,FVector2D B,double Width,FLinearColor Start,FLinearColor End)
        {
            const auto D=(B-A).GetSafeNormal();
            const auto V=FVector2D(D.Y,-D.X)*Width;
            Tri(A-V,A+V,B+V,Start,Start,End);
            Tri(A-V,B+V,B-V,Start,End,End);
        }
        void Star(FVector2D P,double R,FLinearColor Color)
        {
            if(P.X< -30. || P.X>1310. || P.Y< -30. || P.Y>750.) return;
            if(R>1.7)
            {
                const auto Fade=FLinearColor(.0003f,.0004f,.0012f);
                Disc(P,R*5.,.66,Color,Fade,8);
                Disc(P,.66,R*5.,Color,Fade,8);
            }
            Disc(P,R*.82,R*.82,Color,Color*.24f,8);
        }
    };

    bool Render(APlayerController* PC,UTextureRenderTarget2D* FilmTarget,const FInWorldTime& T,bool Still)
    {
        FDrawToRenderTargetContext Context;
        UCanvas* SkyCanvas=nullptr;
        FVector2D Size;
        UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(PC,FilmTarget,SkyCanvas,Size,Context);
        if(!SkyCanvas) return false;
        FField Field;
        Field.Mesh.Reserve(19000);
        const FLinearColor Black(0.f,0.f,.0006f),Haze(.0008f,.002f,.008f);
        Field.Tri({0,0},{1280,0},{1280,720},Black,Black,Haze);
        Field.Tri({0,0},{1280,720},{0,720},Black,Haze,Black);
        const double K=Power();
        const FVector2D Center=FVector2D(640.,360.)+Offset*K;
        const auto Point=[&](double X,double Y){return Center+FVector2D(X,Y)*K;};
        FRandomStream Stars(7317+Target*417);
        for(int I=0;I<5400;++I)
        {
            const double X=Stars.FRandRange(-1540.f,1540.f);
            const double Y=I<2400 ? Stars.FRandRange(-875.f,875.f) :
                115.-.33*X+(Stars.FRand()+Stars.FRand()+Stars.FRand()-1.5)*204.;
            const float Flux=Stars.FRand(),Tint=Stars.FRand();
            const double Radius=.56+Flux*Flux*(I<2400 ? (Flux>.974f ? 2.18 : 1.02) : .33);
            const FLinearColor Shade=Tint<.22f ? FLinearColor(1.f,.72f,.39f) : FLinearColor(.61f+.27f*Tint,.78f,1.f);
            Field.Star(Point(X,Y),Radius*FMath::Sqrt(K),Shade*((I<2400 ? .83f : .18f)*Flux+.025f));
        }
        if(Target<=2)
        {
            const bool Moon=Target==0, ShowRings=Target==1;
            const double Radius=(Moon ? 195. : ShowRings ? 108. : 138.)*K;
            const auto OnBody=[&](double X,double Y){return Center+FVector2D(X,Y)*Radius;};
            const auto RingArc=[&](int Half){
                for(int Band=0;Band<18;++Band)
                {
                    if(Band==5 || Band==14) continue;
                    const double R=1.35+Band*.059;
                    const auto Hue=FLinearColor(.89f,.66f,.37f)*(.33f+.27f*FMath::Cos(Band*2.f));
                    const auto Node=[&](double Angle){
                        const double V=R*FMath::Cos(Angle),W=R*.245*FMath::Sin(Angle);
                        return OnBody(V+.24*W,W-.24*V);
                    };
                    for(int I=0;I<64;++I)
                        Field.Beam(Node((Half+I/64.)*UE_DOUBLE_PI),Node((Half+(I+1)/64.)*UE_DOUBLE_PI),.018*Radius,Hue,Hue);
                }
            };
            if(ShowRings) RingArc(1);
            const double PhaseAngle=Moon ? (T.Day-1)%28*UE_DOUBLE_PI/14.+.64 : .69;
            const double SunX=-.92*FMath::Sin(PhaseAngle),SunZ=.92*FMath::Cos(PhaseAngle);
            const auto Light=[&](double X,double Y){
                const double Z=FMath::Sqrt(FMath::Max(0.,1.-X*X-Y*Y));
                return float(.025+.92*FMath::Clamp(SunX*X-.31*Y+SunZ*Z,0.,1.));
            };
            const auto Color=[&](double X,double Y){
                const float Stripes=float(.64+.14*FMath::Sin(27.*Y+.88*FMath::Sin(6.*X+4.*Y))+.06*FMath::Cos(111.*Y));
                const FLinearColor Hue=Moon ? FLinearColor(.58f,.56f,.53f) : ShowRings ?
                    FLinearColor(.85f,.41f,.12f)*Stripes : FLinearColor(.13f,.57f,.97f)*Stripes;
                return Hue*Light(X,Y);
            };
            // Horizontal chords avoid square pixels on the limb at high power.
            for(int J=0;J<136;++J)
            {
                const double Y=-FMath::Cos(UE_DOUBLE_PI*J/136.),V=-FMath::Cos(UE_DOUBLE_PI*(J+1)/136.);
                const double L=FMath::Sqrt(1.-Y*Y),M=FMath::Sqrt(1.-V*V);
                for(int I=-10;I<10;++I)
                {
                    const double X=L*I*.1,U=L*(I+1)*.1,S=M*I*.1,D=M*(I+1)*.1;
                    Field.Tri(OnBody(X,Y),OnBody(U,Y),OnBody(S,V),Color(X,Y),Color(U,Y),Color(S,V));
                    Field.Tri(OnBody(S,V),OnBody(U,Y),OnBody(D,V),Color(S,V),Color(U,Y),Color(D,V));
                }
            }
            if(Moon)
            {
                FRandomStream Rocks(3835);
                for(int I=0;I<490;++I)
                {
                    const double X=Rocks.FRandRange(-1.f,1.f),Y=Rocks.FRandRange(-1.f,1.f);
                    const double R=I<19 ? Rocks.FRandRange(.08f,.21f) : Rocks.FRandRange(.004f,.043f);
                    if(X*X+Y*Y>(1.-R)*(1.-R)) continue;
                    const auto Base=Color(X,Y);
                    const double W=R*Radius;
                    if(I>=19) Field.Disc(OnBody(X+.13*R,Y+.1*R),W,W,Base,Base*1.18f,10);
                    Field.Disc(OnBody(X,Y),W,W,Base*(I<19 ? .44f : .57f),Base,14);
                }
            }
            if(ShowRings) RingArc(0);
            if(Target==2) Field.Disc(Point(225,-98),14*K,14*K,FLinearColor(.97f,.87f,.73f),Haze,28);
        }
        else
        {
            for(int I=0;I<8;++I)
            {
                const auto& P=Points[Target-3][I];
                Field.Star(Point(P[0],P[1]),(I==1 ? 5. : 3.2)*K,FLinearColor(.82f,.95f,1.f));
            }
        }
        Trail=LocalNews::Meteors(T);
        if(Trail)
        {
            for(int I=0;I<3;++I)
            {
                const double Phase=MeteorPhase(T,I,Still);
                const auto Head=Point((.45-Phase)*854.+(I-1)*390.,-454.+Phase*835.+I*42.);
                const auto Tail=Head+FVector2D(168.,-118.)*K;
                const auto White=FLinearColor(.58f,.91f,1.f);
                Field.Tri(Head+FVector2D(1.3,1.95)*K,Head-FVector2D(1.3,1.95)*K,Tail,White,White,Black);
                Field.Star(Head,3.8*K,White);
            }
        }
        SkyCanvas->K2_DrawTriangle(nullptr,MoveTemp(Field.Mesh));
        UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(PC,Context);
        return true;
    }
    void Overlay(UCanvas* Canvas,float Left,float Top,float Scale) const
    {
        if(!Guides || Target<3) return;
        const auto C=FVector2D(Left+800.*Scale,Top+445.*Scale)+Offset*(Scale*Power());
        const auto P=[&](int I){
            const auto& A=Points[Target-3][I];
            return C+FVector2D(A[0],A[1])*(Scale*Power());
        };
        const auto Visible=[&](FVector2D A){
            return A.X>Left+160*Scale && A.X<Left+1440*Scale && A.Y>Top+85*Scale && A.Y<Top+805*Scale;
        };
        for(int I=0;I<7;++I)
            if(Visible(P(I)) && Visible(P(I+1))) Canvas->K2_DrawLine(P(I),P(I+1),1.3f*Scale,FLinearColor(.18f,.36f,.5f));
    }
};
