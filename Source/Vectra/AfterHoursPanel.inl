#pragma once
// Include once above namespace Vectra in HomeControls.cpp.
#include "LocalNews.h"
#include "AfterHoursComedy.h"
#include "AfterHoursReef.h"
#include "AfterHoursSports.h"
#include "AfterHoursMarket.h"
#include "Kismet/KismetRenderingLibrary.h"
#include "Engine/Canvas.h"
#include "Engine/World.h"
#include "Engine/TextureRenderTarget2D.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "ProceduralMeshComponent.h"
#include "StudioUI.h"

namespace Vectra::AfterHours
{
    // IDs 0..4 retain the local programmes, including the quiz and standby.
    // The second bank can be reached from any channel with Quick + remote.
    struct FPanel
    {
        static bool Has(int32 Id) { return Id>=5 && Id<=8; }
        static int32 Next(int32 Id,bool Extra)
        {
            if (Has(Id)) return Id==8 ? 0 : Id+1;
            if (Extra) return 5;
            return Id>=0 && Id<4 ? Id+1 : 0;
        }
        static const TCHAR* Title(int32 Id)
        {
            switch(Id)
            {
                case 5: return TEXT("8   /   Box Office");
                case 6: return TEXT("10   /   Reef Window");
                case 7: return TEXT("12   /   County Line Finish");
                case 8: return TEXT("15   /   Midnight Market");
                default: return TEXT("Turn off TV");
            }
        }

        // The render target is referenced by the material instance on the
        // registered mesh. The weak handles expire with the apartment actor.
        TWeakObjectPtr<UProceduralMeshComponent> Screen;
        TWeakObjectPtr<UTextureRenderTarget2D> Texture;
        int32 CurrentId=0;
        int32 LastPicture=INDEX_NONE;
        bool WasStill=false;

        void Tune(USceneComponent* Anchor,int32 Id,bool Still,const FInWorldTime& Time)
        {
            CurrentId=Id;
            LastPicture=INDEX_NONE;
            ForecastHour=0;
            LastOffset=INDEX_NONE;
            if(!Has(Id) && Id!=2)
            {
                if(auto* Panel=Screen.Get()) Panel->SetVisibility(false);
                return;
            }
            if(!IsValid(Anchor) || !FApp::CanEverRender() || !FSlateApplication::IsInitialized()) return;
            if(!Screen.IsValid() && !Setup(Anchor)) return;
            // A bright static map washes out in daylight. Restore the film
            // grade when returning to the animated channels.
            if(auto* Display=Cast<UMaterialInstanceDynamic>(Screen->GetMaterial(0)))
            {
                const float Gain=Id==2 ? .23f : 1.f;
                Display->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor(Gain,Gain,Gain,1.f));
            }
            Screen->SetVisibility(true);
            Update(Still,Time);
        }

        void Update(bool Still,const FInWorldTime& Time)
        {
            if(CurrentId==2) { Radar(Time); return; }
            if (!Has(CurrentId)) return;
            auto* Face=Screen.Get();
            auto* Surface=Texture.Get();
            if (!Face || !Surface || !Face->GetWorld() || !FSlateApplication::IsInitialized()) return;
            if (LastPicture!=INDEX_NONE && !Face->WasRecentlyRendered(.3f)) return;
            // Sample the same 24-second clock as the computer. Reduced
            // motion holds one still per four-second caption interval.
            const double Now=Face->GetWorld()->GetTimeSeconds();
            const double Phase=FMath::Fmod(Now+(CurrentId-5)*5.,24.);
            const int32 Index=Still ? FMath::FloorToInt(Phase*.25) : FMath::FloorToInt(Phase*24.);
            if (LastPicture==Index && WasStill==Still) return;
            const float At=Still ? Index*4.f+2.f : Index/24.f;
            FDrawToRenderTargetContext Context;
            UCanvas* Target=nullptr;
            FVector2D Size;
            UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(Face,Surface,Target,Size,Context);
            if(!Target) return;
            FArt Art;
            Art.Faces.Reserve(3100);
            const char* Words=nullptr;
            switch(CurrentId)
            {
                case 5: Words=Comedy(Art,At); break;
                case 6: Words=Reef(Art,At); break;
                case 7: Words=Sports(Art,At); break;
                default: Words=Market(Art,At); break;
            }
            Target->K2_DrawTriangle(nullptr,MoveTemp(Art.Faces));
            const VectraUI::FStudioUI UI(Target,0,0,1.f);
            UI.Rect(0,0,960,46,VectraUI::StudioInk);
            UI.Type(Title(CurrentId),24,23,28,VectraUI::StudioWhite,700);
            UI.Type(TEXT("DRIFT TV"),936,23,25,VectraUI::StudioLime,700,1);
            // Richer live broadcast overlays & progress indicator per Drift TV channel.
            const float ShowPct=FMath::Clamp(At/24.f,0.f,1.f);
            UI.Rect(0,447,960,4,VectraUI::Swatch(0x27363B));
            UI.Rect(0,447,960.f*ShowPct,4,VectraUI::StudioLime);
            if (CurrentId==7)
            {
                // County Line Finish: live race telemetry HUD + photo-finish callout.
                UI.Rect(20,62,258,58,VectraUI::StudioInk.CopyWithNewOpacity(.84f));
                UI.Rect(20,62,4,58,VectraUI::StudioLime);
                const int32 Mph=142+FMath::RoundToInt(FMath::Sin(At*1.7f)*14.f);
                const float Gap=0.014f+FMath::Abs(FMath::Sin(At*.9f))*0.18f;
                UI.Type(FString::Printf(TEXT("%d MPH   •   LAP 3/3"),Mph),34,80,18,VectraUI::StudioWhite,700);
                UI.Type(At>16.f ? TEXT("PHOTO FINISH • CAR 7") : *FString::Printf(TEXT("GAP  +%.3fs"),Gap),
                    34,104,15,VectraUI::StudioLime,700);
            }
            else if (CurrentId==8)
            {
                // Midnight Market: late-night infomercial price starburst bar.
                UI.Rect(732,62,208,68,VectraUI::Swatch(0xC0F65B));
                UI.Type(TEXT("ONLY $19.99"),836,84,24,VectraUI::StudioInk,700,.5f);
                UI.Type(TEXT("LIMITED RUN"),836,112,14,VectraUI::StudioInk,700,.5f);
            }
            else if (CurrentId==6)
            {
                // Reef Window: calm nature-documentary telemetry badge.
                UI.Rect(20,62,238,36,VectraUI::StudioInk.CopyWithNewOpacity(.72f));
                UI.Type(TEXT("REEF CAM • 14m • 76°F"),139,80,16,VectraUI::Swatch(0xC8F0EA),600,.5f);
            }
            else if (CurrentId==5)
            {
                // Box Office: sitcom episode bug.
                UI.Rect(20,62,212,36,VectraUI::StudioInk.CopyWithNewOpacity(.78f));
                UI.Type(TEXT("EP 1 • LIVE AUDIENCE"),126,80,16,VectraUI::StudioLime,700,.5f);
            }
            UI.Rect(0,451,960,89,VectraUI::StudioInk);
            const FString Caption(UTF8_TO_TCHAR(Words));
            const auto Line=[&](const FString& S,float Y)
            {
                UI.Body(S,480,Y,32,VectraUI::StudioWhite,.5f,920);
            };
            int32 Split=INDEX_NONE;
            if(Caption.Len()>43)
            {
                for(int32 I=1; I<Caption.Len()-1; ++I)
                    if(Caption[I]==TEXT(' ') && (Split==INDEX_NONE ||
                       FMath::Abs(I-Caption.Len()/2)<FMath::Abs(Split-Caption.Len()/2))) Split=I;
            }
            if (Split==INDEX_NONE) Line(Caption,495);
            else {Line(Caption.Left(Split),475); Line(Caption.Mid(Split+1),515);}
            UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(Face,Context);
            LastPicture=Index;
            WasStill=Still;
        }

        bool ShowingRadar() const { return CurrentId==2 && Screen.IsValid() && Screen->IsVisible() && LastOffset!=INDEX_NONE; }

        int32 RadarHour() const { return ShowingRadar() ? ForecastHour : INDEX_NONE; }
        void StepRadar(int32 Step)
        {
            if(Step && ShowingRadar()) ForecastHour=(ForecastHour+(Step>0 ? 1 : 6))%7;
        }

    private:
        // Parent to the news root for the wall, stand, rotation and preview
        // transform. Tune sets visibility after the legacy layers propagate.
        bool Setup(USceneComponent* Anchor)
        {
            auto* Owner=Anchor->GetOwner();
            if(!Owner) return false;
            auto* Material=LoadObject<UMaterialInterface>(nullptr,
                TEXT("/Engine/EngineMaterials/Widget3DPassThrough_Opaque.Widget3DPassThrough_Opaque"));
            if(!Material) return false;
            auto* Mesh=NewObject<UProceduralMeshComponent>(Owner);
            Mesh->SetupAttachment(Anchor);
            Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
            Mesh->SetCanEverAffectNavigation(false);
            Mesh->SetCastShadow(false);
            const TArray<FVector> Points={{-47.95,.092,26.95},{47.95,.092,26.95},
                                         {47.95,.092,-26.95},{-47.95,.092,-26.95}};
            const TArray<FVector2D> UV={{0.,0.},{1.,0.},{1.,1.},{0.,1.}};
            const TArray<int32> Triangles={0,2,1,0,3,2};
            TArray<FVector> Normals;
            Normals.Init(FVector::RightVector,4);
            Mesh->CreateMeshSection(0,Points,Triangles,Normals,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
            auto* Display=UMaterialInstanceDynamic::Create(Material,Mesh);
            if(!Display) return false;
            auto* Image=NewObject<UTextureRenderTarget2D>(Mesh);
            Image->ClearColor=FLinearColor::Black;
            Image->InitCustomFormat(960,540,PF_B8G8R8A8,false);
            Image->UpdateResourceImmediate(true);
            Display->SetTextureParameterValue(TEXT("SlateUI"),Image);
            Display->SetVectorParameterValue(TEXT("TintColorAndOpacity"),FLinearColor::White);
            Display->SetVectorParameterValue(TEXT("BackColor"),FLinearColor::Black);
            Mesh->SetMaterial(0,Display);
            Mesh->RegisterComponent();
            Screen=Mesh;
            Texture=Image;
            return true;
        }

        struct FArt
        {
            TArray<FCanvasUVTri> Faces;
            static FVector2D Point(float X,float Y)
            {
                return {FMath::Clamp(X,0.f,960.f),FMath::Clamp(Y,0.f,540.f)};
            }
            void Tri(float X,float Y,float U,float V,float A,float B,uint32 RGB)
            {
                auto& Face=Faces.AddDefaulted_GetRef();
                Face.V0_Pos=Point(X,Y); Face.V1_Pos=Point(U,V); Face.V2_Pos=Point(A,B);
                Face.V0_Color=Face.V1_Color=Face.V2_Color=VectraUI::Swatch(RGB);
            }
            void Rect(float X,float Y,float W,float H,uint32 RGB)
            {
                if(W<=0 || H<=0 || X>=960 || Y>=540 || X+W<=0 || Y+H<=0) return;
                Tri(X,Y,X+W,Y,X+W,Y+H,RGB); Tri(X,Y,X+W,Y+H,X,Y+H,RGB);
            }
            void Line(float X,float Y,float U,float V,float W,uint32 RGB)
            {
                const float DX=U-X,DY=V-Y;
                const float Scale=W*.5f/FMath::Max(.01f,FMath::Sqrt(DX*DX+DY*DY));
                const float A=DY*Scale,B=-DX*Scale;
                Tri(X+A,Y+B,U+A,V+B,U-A,V-B,RGB);
                Tri(X+A,Y+B,U-A,V-B,X-A,Y-B,RGB);
            }
            void Disc(float X,float Y,float RX,float RY,uint32 RGB)
            {
                const int32 Sides=RX+RY>75.f ? 32 : 14;
                const float Angle=2.f*PI/Sides;
                const float C=FMath::Cos(Angle),D=FMath::Sin(Angle);
                float U=1.f,V=0.f;
                for(int32 I=0;I<Sides;++I)
                {
                    const float A=U*C-V*D,B=V*C+U*D;
                    Tri(X,Y,X+RX*U,Y+RY*V,X+RX*A,Y+RY*B,RGB);
                    U=A; V=B;
                }
            }
        };

        // Included inside FPanel. Use the existing TV texture. Radar is a schematic
        // of the moving front, not a second simulation or an online weather service.
        int32 ForecastHour=0;
        int64 LastMinuteShown=-1;
        int32 LastOffset=INDEX_NONE;

        void Radar(const FInWorldTime& Live)
        {
            auto* Face=Screen.Get();
            auto* Surface=Texture.Get();
            if(!Face || !Surface || !Face->GetWorld() || !FSlateApplication::IsInitialized()) return;
            const int64 Minute=int64(Live.Seconds/SecondsPerMinute);
            if(LastOffset==ForecastHour && (LastMinuteShown==Minute || !Face->WasRecentlyRendered(.3f))) return;
            FDrawToRenderTargetContext Context;
            UCanvas* Target=nullptr;
            FVector2D Size;
            UKismetRenderingLibrary::BeginDrawCanvasToRenderTarget(Face,Surface,Target,Size,Context);
            if(!Target) return;

            const auto At=LocalNews::Outlook(Live,ForecastHour);
            const auto Cold=At.Season==3;
            FArt A;
            A.Faces.Reserve(2650);
            A.Rect(0,0,960,540,0x0F1B21);
            A.Rect(18,78,588,356,0x19343C);
            // Cecil County schematic, north up. Keep shore, waterways and road
            // segments underneath the precipitation and the labels above it.
            for(int I=0;I<8;++I) A.Line(52+I*76,78,52+I*76,434,1.5f,0x26454C);
            for(int I=0;I<5;++I) A.Line(18,101+I*76,606,101+I*76,1.5f,0x26454C);
            for(int I=0;I<3;++I)
            {
                const float CX=I==0 ? 74.f : I==1 ? 303.f : 514.f;
                const float CY=I==0 ? 163.f : I==1 ? 134.f : 213.f;
                for(int J=0; J<9; ++J)
                    A.Disc(CX+18.f*(J%3),CY+16.f*(J/3)+12.f*FMath::Sin(float(J)),35,24,0x1D4141);
            }
            A.Tri(180,434,249,372,252,434,0x195B78);
            A.Tri(312,434,396,351,363,434,0x195B78);
            A.Line(396,352,340,312,5,0x236385);
            A.Line(340,312,297,171,4,0x236385);
            A.Line(297,171,325,79,3,0x236385);
            const auto Road=[&A](float X,float Y,float U,float V)
            {
                A.Line(X,Y,U,V,6,0x132B35);
                A.Line(X,Y,U,V,2,0x6D8583);
            };
            Road(19,361,265,313); Road(265,313,605,222);
            Road(104,433,247,358); Road(247,358,385,370); Road(385,370,604,319);
            Road(385,370,312,246); Road(312,246,413,79);
            Road(312,246,91,83);
            // Subtle overcast cloud bands drift under precipitation fronts.
            for(int X=-20;X<=20;X+=2)
            {
                const float CX=312.f+14.f*X;
                const auto Sample=WorldTime(At.Seconds-X*.111*60.*SecondsPerMinute);
                if(Sample.Day!=At.Day || Sample.Overcast<=.18f) continue;
                for(int Y=-10;Y<=11;Y+=2)
                {
                    const float CY=246.f+14.f*Y;
                    const float Patch=.12f*FMath::Sin(.41f*X+.63f*Y)+.08f*FMath::Cos(.57f*Y-.32f*X);
                    if(Sample.Overcast+Patch>.34f)
                        A.Disc(CX,CY,22.f,16.f,0x244752);
                }
            }
            // Directional wind-flow chevrons across the radar map.
            const float WindAng=LocalNews::WindRad(At);
            const FVector2D WDir(FMath::Cos(WindAng),FMath::Sin(WindAng));
            const FVector2D WPerp(-WDir.Y,WDir.X);
            const float WLen=8.f+LocalNews::WindMph(At)*.38f;
            for(int GX=0;GX<4;++GX) for(int GY=0;GY<3;++GY)
            {
                const FVector2D P(92.f+GX*142.f+((GY%2)?42.f:0.f),126.f+GY*114.f);
                const FVector2D Tip=P+WDir*WLen;
                A.Line(P.X,P.Y,Tip.X,Tip.Y,1.6f,0x4E7C84);
                A.Line(Tip.X,Tip.Y,Tip.X-WDir.X*5.f+WPerp.X*4.f,Tip.Y-WDir.Y*5.f+WPerp.Y*4.f,1.6f,0x4E7C84);
                A.Line(Tip.X,Tip.Y,Tip.X-WDir.X*5.f-WPerp.X*4.f,Tip.Y-WDir.Y*5.f-WPerp.Y*4.f,1.6f,0x4E7C84);
            }
            // Every column samples the same front at a small time offset. At the
            // home marker the offset is exactly zero. No invented cells on clear days.
            for(int X=-20;X<=20;++X)
            {
                const float CX=312.f+14.f*X;
                const auto Sample=WorldTime(At.Seconds-X*.111*60.*SecondsPerMinute);
                if(Sample.Day!=At.Day) continue;
                const float Wet=FMath::Max(Sample.Rain,Sample.Snow);
                if(Wet<=.05f) continue;
                for(int Y=-11;Y<=12;++Y)
                {
                    const float CY=246.f+14.f*Y;
                    const float Ripple=.09f*FMath::Sin(.76f*X+.53f*Y)+.07f*FMath::Cos(.91f*Y-.48f*X);
                    const float Level=Y==0 ? Wet : Wet+Ripple-.0027f*Y*Y;
                    if(Level<=.05f) continue;
                    const uint32 Paint=Cold ? (Level>.76f ? 0xC6E8FF : Level>.4f ? 0x759FD5 : 0x486AA4) :
                        (Level>.76f ? 0xF5BE56 : Level>.4f ? 0x14AD80 : 0x0B6667);
                    A.Rect(CX-7.f,CY-7.f,14.2f,14.2f,Paint);
                }
            }
            A.Rect(18,77,588,5,0x0F1B21);
            A.Rect(18,425,588,11,0x0F1B21);
            A.Rect(225,188,174,38,0x101D23);
            A.Rect(354,348,100,33,0x101D23);
            A.Rect(404,101,148,33,0x101D23);
            A.Disc(312,246,12,12,0x111C21);
            A.Disc(312,246,7,7,0xF9F7ED);
            A.Line(55,105,55,137,3,0xE9F4EC);
            A.Tri(55,94,48,111,62,111,0xE9F4EC);
            // Meteorologist outlook banner along bottom of radar map.
            A.Rect(18,388,588,38,0x0F1B21);
            A.Rect(18,388,5,38,0xC0F65B);
            // Right telemetry sidebar + 5-day strip.
            A.Rect(622,78,320,348,0x192C34);
            A.Rect(643,210,278,2,0x39545D);
            A.Rect(643,308,278,2,0x39545D);
            // 5-day mini tiles at bottom of sidebar.
            for(int D=0;D<5;++D)
            {
                const float DX=635.f+D*59.f;
                A.Rect(DX,336,54,82,D==0 ? 0x243E45 : 0x132228);
            }
            for(int I=0;I<7;++I)
            {
                const float X=20.f+132.f*I;
                A.Rect(X,451,126,67,I==ForecastHour ? 0xC0F65B : 0x21363E);
            }
            Target->K2_DrawTriangle(nullptr,MoveTemp(A.Faces));
            const VectraUI::FStudioUI UI(Target,0,0,1.f);
            const auto White=VectraUI::StudioWhite;
            const auto Muted=VectraUI::Swatch(0xB6CCD0);
            const auto Lime=VectraUI::StudioLime;
            UI.Type(TEXT("04"),22,40,33,Lime,700);
            UI.Type(TEXT("CECIL WEATHER"),88,40,33,White,700);
            UI.Type(TEXT("DOPPLER & OUTLOOK"),595,40,24,Muted,600,1);
            UI.Type(TEXT("LIVE  ")+Live.ClockText(),928,40,28,White,600,1);
            UI.Type(TEXT("N"),55,152,20,White,700,.5f);
            UI.Type(TEXT("Cherry Hill"),312,207,24,White,700,.5f,158);
            UI.Type(TEXT("Elkton"),404,364,22,White,600,.5f,92);
            UI.Type(TEXT("Fair Hill"),478,117,22,White,600,.5f,139);
            UI.Body(LocalNews::MeteorologistNote(At),32,407,22,White,0,564);
            UI.Type(!ForecastHour ? FString(TEXT("RIGHT NOW")) : FString(At.Day!=Live.Day ? TEXT("TOMORROW ") : TEXT("AT "))+At.ClockText(),
                644,104,23,Lime,600,0,278);
            UI.Type(FString::Printf(TEXT("%d\u00B0F"),At.TemperatureF()),642,158,54,White,700);
            UI.Body(LocalNews::Conditions(At),920,143,27,White,1);
            UI.Type(LocalNews::NextChange(At),920,183,20,Lime,600,1,168);
            // 2x2 Wind / Gust / Humidity / Barometer grid.
            UI.Type(FString::Printf(TEXT("WIND %s %d"),LocalNews::CompassDir(At),FMath::RoundToInt(LocalNews::WindMph(At))),644,233,19,White,600);
            UI.Type(FString::Printf(TEXT("GUST %d MPH"),FMath::RoundToInt(LocalNews::GustMph(At))),920,233,19,Muted,600,1);
            UI.Type(FString::Printf(TEXT("HUM %d%%"),LocalNews::HumidityPct(At)),644,262,19,White,600);
            UI.Type(FString::Printf(TEXT("%.2f inHg"),LocalNews::BarometerInHg(At)),920,262,19,Muted,600,1);
            UI.Body(FString::Printf(TEXT("%s  •  Precip %d%%"),LocalNews::Surface(At),LocalNews::PrecipChancePct(At)),644,290,18,Lime,0,278);
            // 5-day outlook strip (crisper broadcast typography).
            UI.Type(TEXT("5-DAY OUTLOOK"),644,321,15,Muted,700);
            for(int D=0;D<5;++D)
            {
                int32 Hi=0,Lo=0; bool Wet=false,Sn=false;
                LocalNews::DayHiLo(Live,D,Hi,Lo,Wet,Sn);
                const auto DayT=WorldTime(Live.Seconds+D*1440.*SecondsPerMinute);
                const float CX=662.f+D*59.f;
                UI.Type(D==0 ? TEXT("TOD") : *FString::Printf(TEXT("+%dd"),D),CX,348,16,D==0 ? Lime : Muted,700,.5f);
                UI.Type(LocalNews::ShortCond(DayT),CX,368,14,Sn ? VectraUI::Swatch(0xC6E8FF) : Wet ? Lime : White,700,.5f);
                UI.Type(FString::Printf(TEXT("%d\u00B0"),Hi),CX,388,18,White,700,.5f);
                UI.Type(FString::Printf(TEXT("%d\u00B0"),Lo),CX,408,14,Muted,500,.5f);
            }
            for(int I=0;I<7;++I)
            {
                UI.Type(I ? FString::Printf(TEXT("+%dh"),I) : FString(TEXT("Now")),
                    83.f+132.f*I,484,31,I==ForecastHour ? VectraUI::StudioInk : White,700,.5f);
            }
            UKismetRenderingLibrary::EndDrawCanvasToRenderTarget(Face,Context);
            LastOffset=ForecastHour;
            LastMinuteShown=Minute;
        }
    };
}
