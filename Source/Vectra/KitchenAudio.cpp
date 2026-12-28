#include "KitchenAudio.h"
#include "CoffeeProfile.h"
#include "Kitchen.h"
#include "StudioRecordings.h"

#include "Components/AudioComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Sound/SoundAttenuation.h"
#include "Kismet/GameplayStatics.h"
#include "Math/RandomStream.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Sound/SoundWaveProcedural.h"
#include "TimerManager.h"

namespace KitchenFoley
{
    constexpr int32 Rate=24000;
    constexpr int32 RecordingRate=48000;

    // Set the level once per finished take, never per chunk of running water.
    // Peak limiting is a constant trim so short ceramic attacks stay intact.
    bool SetLevel(TArray<float>& Samples,float RMS,float Ceiling)
    {
        double Energy=0.;
        float Peak=0.f;
        for (float X:Samples)
        {
            if (!FMath::IsFinite(X)) return false;
            Peak=FMath::Max(Peak,FMath::Abs(X));
            Energy+=double(X)*X;
        }
        if (Peak<.001f || Energy<.0001) return false;
        const float Scale=FMath::Min(Ceiling/Peak,RMS*float(FMath::Sqrt(Samples.Num()/Energy)));
        for (float& X:Samples) X*=Scale;
        return true;
    }

    // Soften the close microphone's fizz while preserving the short attacks
    // of individual bubbles. Apply once before leveling the complete take.
    void PotTone(TArray<float>& Samples)
    {
        float Low=0.f;
        for (float& X:Samples)
        {
            Low+=.61f*(X-Low);
            X=.32f*X+.68f*Low;
        }
    }

    // Soften the close-mic hiss without thinning out the low bubbles. Use
    // the same response on the rising boil and the sustained recording.
    void SimmerTone(TArray<float>& Samples)
    {
        float Low=0.f;
        for (float& X:Samples)
        {
            Low+=.34f*(X-Low);
            X=.26f*X+.74f*Low;
        }
    }

    UAudioComponent* Emit(UWorld* World,USoundWaveProcedural* Sound,float Gain,AActor* Room,FVector Point,
                          bool bCourt=false)
    {
        if (!IsValid(Room)) return UGameplayStatics::SpawnSound2D(World,Sound,Gain);
        auto* Range=NewObject<USoundAttenuation>(Sound);
        auto& Settings=Range->Attenuation;
        Settings.bSpatialize=true;
        // Court physics already includes distance in impact strength. Apply
        // direction without a second falloff that would hide a distant net.
        Settings.bAttenuate=!bCourt;
        if (bCourt)
        {
            Settings.NonSpatializedRadiusStart=105.f;
            Settings.NonSpatializedRadiusEnd=26.f;
        }
        Settings.AttenuationShape=EAttenuationShape::Sphere;
        Settings.DistanceAlgorithm=EAttenuationDistanceModel::Linear;
        // The counter already supplies its distance envelope. Only attenuate
        // beyond reach so a moving listener can leave a long fill behind.
        Settings.AttenuationShapeExtents=FVector(180.,0.,0.);
        Settings.FalloffDistance=400.f;
        return UGameplayStatics::SpawnSoundAtLocation(World,Sound,Room->GetActorTransform().TransformPosition(Point),
            FRotator::ZeroRotator,Gain,1.f,0.f,Range,nullptr,true);
    }

    // A little filtered friction under short, irregular resonances. Seed each
    // take locally so neither rendering nor cooking advances gameplay RNGs.
    struct FTake
    {
        FRandomStream Random;
        TArray<float> Wave;
        int32 PlaybackRate;

        FTake(float Duration,int32 Seed,int32 InRate=Rate) : Random(Seed), PlaybackRate(InRate)
        {
            Wave.SetNumZeroed(FMath::CeilToInt(Duration*PlaybackRate));
        }

        // Recordings already have their own room and attack. Only blend
        // sustained streams at a wrap. Never replay a closing latch or bite.
        bool Layer(const TCHAR* Name,float At,float Length,float Level,float Speed=1.f,bool Stream=false)
        {
            TArray<float> Source;
            if (!Vectra::CopyRecording(Name,Source) || Source.Num()<96) return false;
            const int32 Start=FMath::RoundToInt(At*RecordingRate);
            Speed*=Random.FRandRange(.988f,1.012f);
            const int32 Usable=Source.Num()-2;
            const int32 Count=FMath::Min(FMath::RoundToInt(Length*RecordingRate),Wave.Num()-Start);
            if (Count<1) return false;
            const int32 Fade=Stream ? FMath::Min(Usable/5,RecordingRate/22) : 0;
            const int32 Frames=Stream ? Count : FMath::Min(Count,int32(Usable/Speed));
            const auto Read=[&](float T)
            {
                const int32 J=int32(T);
                return FMath::Lerp(Source[J],Source[J+1],T-J);
            };
            float Position=Stream ? Random.FRand()*FMath::Max(0.f,Usable-Frames*Speed) : 0.f;
            for (int32 I=0;I<Frames;++I)
            {
                if (Position>=Usable)
                {
                    if (!Fade) break;
                    Position-=Usable-Fade;
                }
                float X=Read(Position);
                if (Fade && Position>=Usable-Fade)
                {
                    const float Next=Position-(Usable-Fade);
                    X=FMath::Lerp(X,Read(Next),Next/Fade);
                }
                const float Attack=FMath::Min(1.f,I/(Stream ? 384.f : 40.f));
                const float Release=FMath::Min(1.f,(Frames-1-I)/(Stream ? 1872.f : 528.f));
                Wave[Start+I]+=X*Level*Attack*Release;
                Position+=Speed;
            }
            return Frames>0;
        }

        // Fit a whole take to an animation window, including the release.
        // Read directly from the immutable bank. Never loop a motor stop,
        // splash or closing click to extend an action.
        bool Master(const TCHAR* Name,float At,float Length,float Level=1.f,bool Fit=false)
        {
            const auto* Data=Vectra::StudioMaster(Name);
            if (!Data || Data->Num()<96 || PlaybackRate!=RecordingRate) return false;
            const int32 Start=FMath::RoundToInt(At*PlaybackRate);
            const int32 End=FMath::Min(Wave.Num(),FMath::RoundToInt((At+Length)*PlaybackRate));
            const int32 Frames=Fit ? End-Start : FMath::Min(End-Start,Data->Num());
            if (Start<0 || Frames<2) return false;
            const float Step=float(Data->Num()-1)/(Frames-1);
            for (int32 I=0;I<Frames;++I)
            {
                const float Position=FMath::Min(I*Step,float(Data->Num()-1));
                const int32 J=FMath::Min(int32(Position),Data->Num()-2);
                const float Sample=FMath::Lerp(float((*Data)[J]),float((*Data)[J+1]),Position-J);
                const float Edge=FMath::Min(1.f,FMath::Min(I/48.f,(Frames-1-I)/480.f));
                Wave[Start+I]+=Sample*(Level/32768.f)*Edge;
            }
            return true;
        }

        bool Fill(Vectra::EKitchenCue Cue)
        {
            using E=Vectra::EKitchenCue;
            const bool Tank=Cue==E::FillTank,Pan=Cue==E::FillPan,Can=Cue==E::FillCan;
            const float Hit=Tank ? .186f : Pan ? .132f : Can ? .134f : .142f;
            const float Length=Pan ? 2.f : Can ? 1.57f : 1.65f;
            if (Pan || Tank || Can)
            {
                static constexpr const TCHAR* Watering[]={TEXT("PourHD2"),TEXT("PourHD3"),TEXT("PourHD4")};
                static int32 NextWatering=0;
                const TCHAR* Take=Can ? Watering[NextWatering] : Tank ? TEXT("PourHD1") : TEXT("PourHD0");
                if (Can) NextWatering=(NextWatering+1)%3;
                if (Master(Take,Hit,Length,1.f,true))
                {
                    // Only the initial tap opening precedes the recorded vessel.
                    Layer(TEXT("Tap"),.003f,Hit+.035f,.26f);
                    return SetLevel(Wave,.024f,.225f);
                }
            }
            if (Can)
            {
                static const TCHAR* const Cans[]={TEXT("SteelCan"),TEXT("CanB"),TEXT("CanC")};
                static int32 NextCan=0;
                if (Layer(Cans[NextCan],.003f,1.84f,1.f) ||
                    (NextCan!=0 && Layer(Cans[0],.003f,1.84f,1.f)))
                {
                    NextCan=(NextCan+1)%3;
                    Layer(TEXT("Tap"),.003f,Length,.28f,.95f,true);
                    PotTone(Wave);
                    return SetLevel(Wave,.024f,.225f);
                }
            }
            // The reservoir has a hollow, damped plastic wall. Excite it
            // with the stream itself, shortening the echo as the air gap falls.
            // The narrow can needs splashes and air pockets. Borrow water from
            // the cup take, leaving its ceramic rim out of this cue.
            const TCHAR* Vessel=Tank ? TEXT("Tap") : Pan ? TEXT("Pan") : TEXT("Cup");
            if (!Layer(Vessel,Hit,Length,1.f,Tank ? .83f : Can ? .79f : 1.f,!Can) &&
                (Tank || !Layer(TEXT("Tap"),Hit,Length,1.f,Pan ? .92f : 1.04f,true)) &&
                !Layer(TEXT("Pour"),Hit,Length,1.f,Tank ? .83f : 1.f,true)) return false;
            // A narrow opening deepens the pour in the watering can. The
            // shallow pan has a short spray at impact, then a broad surface.
            if (Pan) Layer(TEXT("Spray"),Hit,.31f,.21f,.78f,true);
            const int32 First=FMath::RoundToInt(Hit*RecordingRate);
            float Low=0.f;
            for (int32 I=First;I<Wave.Num();++I)
            {
                const float U=FMath::Min(1.f,(I-First)/(Length*RecordingRate));
                Low+=(Tank ? .20f : Pan ? .43f : Can ? .32f : .72f)*(Wave[I]-Low);
                const float Delay=Can ? 251.f-106.f*U*U :
                    (Tank ? 205.f : Pan ? 144.f : 50.f)*(1.f-.32f*U);
                const int32 Gap=int32(Delay);
                // Preserve the selected ceramic take. Interpolate the other
                // moving delays so each one-sample jump doesn't tick.
                const float Echo=Cue==E::FillCup ? Wave[I-Gap] :
                    FMath::Lerp(Wave[I-Gap],Wave[I-Gap-1],Delay-Gap);
                const float WallGain=Tank ? .51f : Pan ? .24f : Can ? .18f-.12f*U : .14f;
                const float Body=Tank ? Low : Pan ? .47f*Low+.53f*Wave[I] :
                    Can ? .84f*Low+.16f*Wave[I] : Wave[I]-.22f*Low;
                Wave[I]=Body*(1.f-.23f*U)+WallGain*Echo;
            }
            // Keep the common valve and airborne stream behind the splash.
            Layer(TEXT("Tap"),.003f,Length,Can ? .43f : .25f,Can ? .89f : 1.f,true);
            if (Can)
            {
                // The thin shell rings briefly when empty. Let the last
                // drops settle after the handle shuts, before the lift.
                Layer(TEXT("WaterPlant"),Hit,.29f,.31f,.89f);
                Ring(Hit,631.f,43.f,.115f,.044f);
                Ring(Hit+.006f,246.f,47.f,.128f,.066f);
                Ring(Length+.132f,653.f,-184.f,.053f,.045f);
                Ring(Length+.212f,804.f,-204.f,.042f,.021f);
                PotTone(Wave);
            }
            else if (!Tank) Layer(TEXT("Dish"),Hit,Pan ? .15f : .084f,.14f,Pan ? .64f : 1.08f);
            // A few exceptional ceramic peaks otherwise pull the entire fill
            // several dB below the tank. Keep body levels comparable, with a
            // smooth knee only on those transients and a 0.225 upper bound.
            if (!SetLevel(Wave,.024f,.56f)) return false;
            for (float& X:Wave)
            {
                const float Excess=FMath::Abs(X)-.161f;
                if (Excess>0.f) X=FMath::Sign(X)*(.161f+Excess/(1.f+Excess/.064f));
            }
            return true;
        }

        bool MixRecording(Vectra::EKitchenCue Cue,int32 ServingIndex)
        {
            using E=Vectra::EKitchenCue;
            float RMS=.018f;
            switch (Cue)
            {
            case E::FillCup: case E::FillTank: case E::FillPan: case E::FillCan: return Fill(Cue);
            case E::Beans:
                if (!Layer(TEXT("Beans"),.118f,.64f,1.f)) return false;
                Layer(TEXT("Bag"),0.f,.14f,.36f,.92f);
                RMS=.027f;
                break;
            case E::Boil:
                if (!Layer(TEXT("Simmer"),0.f,1.81f,1.f,1.f,true)) return false;
                SimmerTone(Wave);
                for (int32 I=0;I<Wave.Num();++I)
                {
                    const float T=float(I)/RecordingRate;
                    // The loop takes over 1.71 seconds after ignition. Ease
                    // the full boil down and overlap the hiss at equal power.
                    const float Heat=.23f+.77f*FMath::SmoothStep(.09f,1.32f,T);
                    const float Settle=1.f-.45f*FMath::SmoothStep(1.35f,1.71f,T);
                    Wave[I]*=Heat*Settle*FMath::Sqrt(1.f-FMath::SmoothStep(1.71f,1.81f,T));
                }
                RMS=.016f;
                break;
            case E::Egg:
                // The two halves enter the broth at .59 and .73 seconds.
                // Use just the wet attack, without the packet or the drain.
                if(!Layer(TEXT("NoodleHD1"),0.f,.117f,.78f,.91f)) return false;
                Layer(TEXT("NoodleHD1"),.142f,.112f,.57f,1.06f);
                PotTone(Wave);
                RMS=.007f;
                break;
            case E::Noodles:
            {
                // Drop starts at 420 ms and reaches the broth about 170 ms
                // later. This cue fires at 450 ms, just as the bag tips.
                static bool Alternate=false;
                const TCHAR* Drop=Alternate ? TEXT("NoodleHD1") : TEXT("NoodleHD0");
                Alternate=!Alternate;
                if (Master(Drop,.14f,.64f))
                {
                    Layer(TEXT("Bag"),.002f,.15f,.40f,1.12f);
                    break;
                }
                // One displacement of broth, then a short drain off the block.
                // The pour recording has about 110 ms of quiet lead-in.
                if (!Layer(TEXT("Pour"),.014f,.42f,.88f,.89f) &&
                    !Layer(TEXT("Pan"),.139f,.30f,.86f,.90f) &&
                    !Layer(TEXT("Tap"),.139f,.30f,.86f,.76f)) return false;
                Layer(TEXT("Bag"),.002f,.19f,.36f,1.12f);
                Layer(TEXT("Pan"),.141f,.13f,.27f,.83f);
                Ring(.134f,123.f,109.f,.151f,.082f);
                PotTone(Wave);
                RMS=.018f;
                break;
            }
            case E::Eat:
            {
                if(ServingIndex>=3 && ServingIndex<=5)
                {
                    // A short dry bite and a light plate contact instead of noodles.
                    const int32 Index=ServingIndex-3;
                    static const TCHAR* const Crust[]={TEXT("BiteA"),TEXT("BiteB"),TEXT("BiteC")};
                    static const TCHAR* const ToastTakes[]={TEXT("ToastA"),TEXT("ToastB"),TEXT("ToastC")};
                    if(!Layer(ToastTakes[Index],.008f,.61f,.80f) &&
                       !Layer(Crust[Index],.008f,.39f,.72f,.79f+.04f*Index))
                        Layer(TEXT("Bag"),.012f,.086f,.25f,.74f);
                    Layer(TEXT("Dish"),.30f,.11f,.18f,.93f);
                    RMS=.0052f;
                    break;
                }
                // Keep the first and last bites tied to the bowl. Alternate
                // only the middle performance. The chopsticks reach the mouth
                // about 600 ms after pickup, following a light bowl contact.
                static bool AlternatePull=false;
                const bool Last=ServingIndex==2;
                const TCHAR* Pull=Last ? TEXT("EatHD2") : ServingIndex==1 ?
                    (AlternatePull ? TEXT("EatHD3") : TEXT("EatHD1")) : TEXT("EatHD0");
                if (ServingIndex==1) AlternatePull=!AlternatePull;
                if (Master(Pull,.55f,1.20f))
                {
                    Layer(TEXT("Dish"),.004f,.107f,Last ? .25f : .34f,Last ? 1.20f : 1.11f);
                    RMS=Last ? .010f : .0115f;
                    break;
                }
                // Index the actual serving. A skipped bite, mute or a restored
                // company must never change which take opens the next bowl.
                static const TCHAR* const Meals[]={TEXT("Eat2"),TEXT("Eat3")};
                const int32 Pick=ServingIndex==1 ? 1 : 0;
                if (!Layer(Meals[Pick],.012f,1.75f,.8f,Last ? 1.052f : 1.f) &&
                    !Layer(Meals[1u-Pick],.012f,1.75f,.8f)) return false;
                // Keep the full pull. The stick return is a separate event.
                if (!Layer(TEXT("Dish"),.004f,.107f,Last ? .32f : .54f,Last ? 1.22f : 1.14f))
                {
                    Ring(.009f,813.f,11.f,.112f,.12f);
                    Ring(.034f,1331.f,29.f,.08f,.08f);
                }
                RMS=Last ? .0108f : .0125f;
                break;
            }
            case E::Sip:
            {
                if (ServingIndex==2)
                {
                    static const TCHAR* const Glass[]={TEXT("WaterSipA"),TEXT("WaterSipB"),TEXT("WaterSipC")};
                    static int32 NextWater=0;
                    if (Layer(Glass[NextWater],.009f,.71f,1.f))
                    {
                        NextWater=(NextWater+1)%3;
                        PotTone(Wave);
                        RMS=.012f;
                        break;
                    }
                }
                // The second sip is much brighter than the first. Soften the
                // short intake and leave the preferred opening sip intact.
                const bool Second=ServingIndex==1 && Layer(TEXT("Sip2"),.013f,.56f,1.f,.94f);
                if (Second) PotTone(Wave);
                else if (!Layer(TEXT("Sip"),.013f,.56f,1.f)) return false;
                RMS=Second ? .0105f : .013f;
                break;
            }
            case E::Bag: case E::Tear:
            {
                // The two packet recordings have different folds. Keep the
                // grip low under the seam tear and soften isolated foil spikes
                // before setting the level so the whole movement is audible.
                const bool Tear=Cue==E::Tear;
                if (!Layer(TEXT("Bag"),Tear ? .097f : .002f,Tear ? .345f : .36f,
                           1.f,Tear ? 1.13f : .91f)) return false;
                Layer(TEXT("Cloth"),.003f,Tear ? .21f : .325f,Tear ? .25f : .32f,Tear ? 1.08f : .83f);
                float Fold=0.f;
                for (float& X:Wave)
                {
                    Fold+=.47f*(X-Fold);
                    const float Foil=.72f*Fold+.28f*X;
                    X=Foil/(1.f+4.f*FMath::Abs(Foil));
                }
                return SetLevel(Wave,Tear ? .0082f : .0064f,.132f);
            }
            case E::Cupboard: case E::CloseCupboard:
            {
                // The upper panels slide for 1/2.63 s. Land the new close
                // latch at the stop. The original take has 89 ms of lead.
                const bool Opening=Cue==E::Cupboard;
                if (Master(Opening ? TEXT("CabinetHD0") : TEXT("CabinetHD1"),Opening ? .015f : .363f,.41f))
                    return SetLevel(Wave,.014f,.174f);
                if (!Layer(TEXT("Cupboard"),Opening ? .002f : .284f,.31f,
                           Opening ? .74f : .95f,Opening ? 1.02f : .93f)) return false;
                Layer(Opening ? TEXT("Slide") : TEXT("SlideClose"),.030f,.32f,.16f,1.13f);
                if (Opening) Layer(TEXT("Latch"),.295f,.165f,.43f,.95f);
                return SetLevel(Wave,.014f,.174f);
            }
            case E::Tank:
                // Plastic catch at the base of the cartridge. Retain the
                // short synthesized detent if the recording is unavailable.
                if (!Layer(TEXT("Latch"),.002f,.228f,.9f,1.10f)) return false;
                Ring(.066f,263.f,36.f,.092f,.038f);
                return SetLevel(Wave,.009f,.16f);
            case E::PanDown:
                if (!Layer(TEXT("Dish"),.002f,.28f,1.f,.72f)) return false;
                // A heavy base meets the hob. Keep a little handle movement
                // after contact, rather than boosting the long silent tail.
                Ring(.042f,191.f,9.f,.142f,.073f);
                Layer(TEXT("Latch"),.072f,.137f,.19f,.93f);
                RMS=.011f;
                break;
            case E::CanDown:
                if (!Layer(TEXT("Dish"),.002f,.21f,.68f,.77f)) return false;
                Ring(.028f,632.f,31.f,.149f,.065f);
                Ring(.039f,1064.f,8.f,.093f,.032f);
                break;
            case E::SetDown: Layer(TEXT("Dish"),.002f,.176f,1.f); break;
            case E::StickDown:
                if (!Layer(TEXT("Dish"),.002f,.093f,.5f,1.22f)) return false;
                Ring(.026f,859.f,36.f,.064f,.066f);
                Ring(.051f,1027.f,23.f,.051f,.041f);
                RMS=.010f;
                break;
            case E::Grinder:
            {
                // Leave the coast clear of the earliest extraction. The
                // machine still applies the selected burr pitch to the voice.
                static bool Alternate=false;
                const TCHAR* Burr=Alternate ? TEXT("GrinderHD1") : TEXT("GrinderHD0");
                Alternate=!Alternate;
                if (!Master(Burr,0.f,1.47f,1.f,true)) return false;
                RMS=.022f;
                break;
            }
            case E::Pour:
            {
                // Six pump / stream combinations, with the last drops after
                // the motor stops. Both share the brew profile's sample clock.
                static constexpr const TCHAR* Crema[]={TEXT("CremaHD0"),TEXT("CremaHD1"),TEXT("CremaHD2")};
                static int32 Next=0;
                const int32 Pair=Next;
                Next=(Next+1)%6;
                const float Duration=float(Wave.Num())/RecordingRate;
                if (!Master(Pair%2 ? TEXT("PumpHD1") : TEXT("PumpHD0"),.004f,.88f*Duration,.66f,true) ||
                    !Master(Crema[Pair%3],.108f,Duration-.108f,1.f,true)) return false;
                RMS=.016f;
                break;
            }
            }
            return SetLevel(Wave,RMS,.21f);
        }

        void Rustle(float At,float Length,float Volume,float Low,float High)
        {
            const int32 First=FMath::RoundToInt(At*PlaybackRate);
            const int32 Count=FMath::Min(FMath::RoundToInt(Length*PlaybackRate),Wave.Num()-First);
            float A=0.f,B=0.f;
            for (int32 I=0;I<Count;++I)
            {
                A+=High*(2.f*Random.FRand()-1.f-A);
                B+=Low*(A-B);
                const float Window=FMath::Min(1.f,FMath::Min(I,Count-1-I)/float(FMath::Max(9,Count/8)));
                Wave[First+I]+=(A-B)*Volume*Window;
            }
        }

        void Ring(float At,float Hz,float Drop,float Length,float Volume)
        {
            const int32 First=FMath::RoundToInt(At*PlaybackRate);
            const int32 Count=FMath::Min(FMath::RoundToInt(Length*PlaybackRate),Wave.Num()-First);
            float Phase=0.f;
            for (int32 I=0;I<Count;++I)
            {
                const float Tail=1.f-float(I)/Count;
                Phase+=(2.f*UE_PI/PlaybackRate)*(Hz+Drop*Tail*Tail);
                Wave[First+I]+=FMath::Sin(Phase)*Tail*Tail*Tail*FMath::Min(1.f,I/18.f)*Volume;
            }
        }

        void Water(float At,float Length,float Gain,bool Rising)
        {
            Rustle(At,Length,.143f*Gain,.043f,.38f);
            Rustle(At,Length,.076f*Gain,.014f,.14f);
            for (float T=0.f;T<Length;T+=Random.FRandRange(.007f,.029f))
            {
                const float Pitch=Random.FRandRange(510.f,2130.f)*(Rising ? .66f+.48f*T/Length : .61f);
                const float Bubble=Gain*Random.FRandRange(.009f,.039f);
                Ring(At+T,Pitch,-.23f*Pitch,Random.FRandRange(.017f,.053f),Bubble);
                Rustle(At+T,.031f,Bubble*2.01f,.157f,.56f);
            }
        }

        void Faucet(float Length,bool Cup,bool Tank,bool Can)
        {
            Rustle(.004f,.048f,.13f,.054f,.35f);
            Ring(.009f,328.f,83.f,.07f,.051f);
            const float Hit=Tank ? .186f : Cup ? .142f : Can ? .134f : .132f;
            if (Can) Ring(Hit,631.f,43.f,.117f,.061f);
            Rustle(.026f,Length,.052f,.071f,.32f);
            // Thin jet in air, then turbulent impact in a rising cavity.
            Rustle(Hit,Length,Tank ? .149f : .125f,.045f,Tank ? .19f : Cup ? .41f : .29f);
            Rustle(Hit,.085f,.159f,.051f,.48f);
            // Vessel air resonance climbs as the stream displaces it.
            for (float T=0.f;T<Length-.046f;T+=Random.FRandRange(.009f,.035f))
            {
                const float U=T/Length;
                const float Hz=(Tank ? 243.f : Cup ? 481.f : 164.f)*(1.f+.68f*U*U)*Random.FRandRange(.83f,1.17f);
                Ring(T+Hit,Hz,-.15f*Hz,Tank ? .054f : .082f,Random.FRandRange(.016f,.041f));
                Rustle(T+Hit,.022f,.092f*(1.f-.40f*U),.06f,Cup ? .59f : .35f);
                if (!Tank && U<.6f) Ring(T+Hit,Cup ? 1430.f : 738.f,0.f,.10f,.014f*(1.f-U));
            }
            Rustle(Length+.039f,.042f,.11f,.062f,.32f);
            Rustle(Length+.213f,.043f,.074f,.031f,.39f);
            Ring(Length+.215f,Tank ? 396.f : Cup ? 846.f : 511.f,-143.f,.052f,.021f);
        }

        void Simmer()
        {
            const float Duration=float(Wave.Num())/Rate;
            float Air=0.f,Low=0.f;
            for (float& Sample:Wave)
            {
                Air+=.224f*(Random.FRand()*2.f-1.f-Air);
                Low+=.036f*(Air-Low);
                Sample+=(Air-Low)*.103f;
            }
            for (float T=.003f;T<Duration;T+=Random.FRandRange(.017f,.089f))
            {
                const float Hz=Random.FRandRange(255.f,890.f);
                const float Level=Random.FRandRange(.019f,.066f);
                Ring(T,Hz,-.35f*Hz,.065f,Level);
                Rustle(T,.041f,Level*1.64f,.062f,.41f);
                Ring(T+.014f,Hz*1.31f,-.29f*Hz,.029f,.48f*Level);
            }
        }

        void Foil(float At,float Length,float Gain)
        {
            Rustle(At,Length,.081f*Gain,.09f,.51f);
            for (float T=0.f;T<Length;T+=Random.FRandRange(.004f,.024f))
            {
                const float Fold=Gain*Random.FRandRange(.048f,.161f);
                Rustle(At+T,Random.FRandRange(.004f,.016f),Fold,.19f,.78f);
                Ring(At+T,Random.FRandRange(630.f,1920.f),-280.f,.013f,.18f*Fold);
            }
        }

        void Beans()
        {
            Foil(.003f,.095f,.73f);
            Rustle(.046f,.424f,.068f,.089f,.37f);
            // First beans strike an empty hopper. As the bed fills the later
            // arrivals land more softly and the last few scatter separately.
            for (int32 I=0;I<64;++I)
            {
                const float T=I/63.f;
                const float At=.121f+.469f*T+Random.FRandRange(-.008f,.011f);
                const float Force=Random.FRandRange(.56f,1.18f)*(1.f-.41f*T);
                const float Pitch=Random.FRandRange(556.f,974.f);
                Rustle(At,.011f,.15f*Force,.115f,.62f);
                Ring(At,Pitch,72.f,.031f,.060f*Force);
                if (I%4==0) Ring(At,322.f,28.f,.073f,.052f*Force);
                Ring(At+.001f,Pitch*2.49f,95.f,.019f,.035f*Force);
                if (I%3==1)
                {
                    const float Hop=At+Random.FRandRange(.022f,.049f);
                    Rustle(Hop,.009f,.097f*Force,.13f,.56f);
                    Ring(Hop,Pitch*.81f,33.f,.022f,.037f*Force);
                }
            }
            for (float T=.61f;T<.743f;T+=Random.FRandRange(.029f,.064f))
            {
                Rustle(T,.012f,.108f,.056f,.56f);
                Ring(T,Random.FRandRange(440.f,690.f),65.f,.044f,.042f);
            }
        }

        void Grinder()
        {
            // A loaded burr slows unevenly, runs free as the last beans
            // clear the chamber and coasts down before the pump takes over.
            Rustle(.002f,.037f,.164f,.049f,.37f);
            Ring(.003f,307.f,133.f,.076f,.087f);
            float Phase=0.f,Outer=0.f,Inner=0.f,Load=0.f;
            const int32 Stop=FMath::Min(Wave.Num(),int32(1.4f*Rate));
            for (int32 I=0;I<Stop;++I)
            {
                const float T=float(I)/Rate;
                const float Ramp=FMath::SmoothStep(.019f,.175f,T);
                const float Coast=FMath::SmoothStep(1.103f,1.397f,T);
                const float Grind=FMath::SmoothStep(.101f,.247f,T)*(1.f-FMath::SmoothStep(.84f,1.121f,T));
                const float Noise=Random.FRand()*2.f-1.f;
                Load+=.0057f*(Noise-Load);
                Outer+=.29f*(Noise-Outer);
                Inner+=.042f*(Outer-Inner);
                const float Speed=(.61f+.39f*Ramp)*(1.f-.58f*Coast)*(1.f-Grind*(.089f+.48f*Load));
                Phase+=Speed*(2.f*UE_PI*143.f/Rate);
                const float Motor=.025f*FMath::Sin(Phase)+.011f*FMath::Sin(Phase*2.03f)+
                    .009f*FMath::Sin(Phase*4.f)+.005f*FMath::Sin(Phase*7.f);
                const float Friction=(Outer-Inner)*(.078f+.128f*Grind)*(.87f+.13f*FMath::Sin(.37f*Phase));
                Wave[I]+=Ramp*(1.f-Coast)*(Motor+Friction);
            }
            for (float T=.109f;T<1.112f;T+=Random.FRandRange(.002f,.012f))
            {
                const float Force=Random.FRandRange(.036f,.157f)*(1.f-.66f*FMath::SmoothStep(.84f,1.12f,T));
                Rustle(T,Random.FRandRange(.006f,.021f),Force,.14f,.61f);
                Ring(T,Random.FRandRange(331.f,966.f),224.f,.026f,.26f*Force);
            }
            Rustle(1.365f,.096f,.15f,.028f,.301f);
            Ring(1.376f,193.f,51.f,.123f,.073f);
            Rustle(1.426f,.269f,.103f,.032f,.16f);
        }

        void Reflection(float Delay,float Gain)
        {
            const int32 N=FMath::RoundToInt(PlaybackRate*Delay);
            for (int32 I=Wave.Num()-1;I>=N;--I) Wave[I]+=Gain*Wave[I-N];
        }

        void Queue(USoundWaveProcedural* Sound,float Gain,bool Continuous=false)
        {
            TArray<int16> Samples;
            Samples.SetNumUninitialized(Wave.Num());
            for (int32 I=0;I<Wave.Num();++I)
            {
                const float Edge=Continuous ? 1.f : FMath::Min(1.f,FMath::Min(I,Wave.Num()-1-I)/120.f);
                Samples[I]=int16(FMath::Clamp(Wave[I]*Gain*Edge,-.75f,.75f)*32767.f);
            }
            Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
        }

        UAudioComponent* Play(UWorld* World,float Gain,AActor* Room=nullptr,FVector Point=FVector::ZeroVector,
                              bool bCourt=false,FTimerHandle* Cleanup=nullptr)
        {
            auto* Sound=NewObject<USoundWaveProcedural>();
            Sound->SetSampleRate(PlaybackRate);
            Sound->NumChannels=1;
            Sound->Duration=float(Wave.Num())/PlaybackRate;
            Queue(Sound,Gain);
            auto* Channel=Emit(World,Sound,1.f,Room,Point,bCourt);
            if (Channel)
            {
                FTimerHandle Timer;
                World->GetTimerManager().SetTimer(Timer,FTimerDelegate::CreateWeakLambda(Channel,
                    [Channel](){Channel->Stop();}),Sound->Duration+.08f,false);
                if (Cleanup) *Cleanup=Timer;
            }
            return Channel;
        }
    };

    bool Available(UWorld* World)
    {
        static const bool Silent=FParse::Param(FCommandLine::Get(),TEXT("nosound"));
        return !Silent && IsValid(World) && !World->bIsTearingDown && World->AllowAudioPlayback();
    }
}

UAudioComponent* Vectra::UpdateSimmer(UWorld* World,UAudioComponent* Voice,float Gain,AActor* Room,FKitchenLoop& Loop)
{
    Gain=KitchenFoley::Available(World) ? Gain*FxGain(World) : 0.f;
    if (Gain<=.001f)
    {
        if (IsValid(Voice)) Voice->Stop();
        return nullptr;
    }
    auto* Sound=IsValid(Voice) && Voice->IsPlaying() ? Cast<USoundWaveProcedural>(Voice->Sound.Get()) : nullptr;
    const bool Start=!Sound;
    if (Start)
    {
        // Copy the pot once. Refills consume this instance in order without
        // restarting the recording or normalizing every individual bubble.
        if (Loop.Recording.IsEmpty())
        {
            Loop.Cursor=0;
            if (CopyRecording(TEXT("Simmer"),Loop.Recording))
            {
                KitchenFoley::SimmerTone(Loop.Recording);
                if (Loop.Recording.Num()<KitchenFoley::RecordingRate/3 ||
                    !KitchenFoley::SetLevel(Loop.Recording,.019f,.153f)) Loop.Recording.Reset();
            }
        }
        Sound=NewObject<USoundWaveProcedural>();
        Sound->SetSampleRate(Loop.Recording.Num() ? KitchenFoley::RecordingRate : KitchenFoley::Rate);
        Sound->NumChannels=1;
        Sound->bLooping=true;
    }
    // Mono int16. At most half a second in reserve before we enqueue
    // one fresh batch. No timers, new channels or work on the mixer thread.
    if (Loop.Recording.Num() && Sound->GetAvailableAudioByteCount()<KitchenFoley::RecordingRate)
    {
        const int32 Fade=FMath::Min(KitchenFoley::RecordingRate/6,Loop.Recording.Num()/4);
        const int32 Cut=Loop.Recording.Num()-Fade;
        TArray<int16> Samples;
        Samples.SetNumUninitialized(KitchenFoley::RecordingRate);
        // Vary the return point on the 5.6 s pot take. Only choose a new
        // head when this batch holds the entire overlap. A split splice
        // always uses zero on both sides, including shorter replacement takes.
        int32 Head=0;
        if (Loop.Recording.Num()>3*Samples.Num() && Loop.Cursor<=Cut &&
            Loop.Recording.Num()-Loop.Cursor<=Samples.Num())
        {
            FRandomStream Cycle(int32(FMath::Fmod(World->GetTimeSeconds(),73.)*977.));
            Head=Cycle.RandRange(0,Samples.Num());
        }
        for (int32 I=0;I<Samples.Num();++I)
        {
            float X=Loop.Recording[Loop.Cursor];
            if (Loop.Cursor>=Cut)
            {
                const float U=float(Loop.Cursor-Cut)/Fade;
                X=X*FMath::Sqrt(1.f-U)+Loop.Recording[Head+Loop.Cursor-Cut]*FMath::Sqrt(U);
            }
            if (Start && I<4800) X*=FMath::Sqrt(FMath::SmoothStep(0.f,4800.f,float(I)));
            Samples[I]=int16(X*32767.f);
            if (++Loop.Cursor==Loop.Recording.Num()) Loop.Cursor=Head+Fade;
        }
        Sound->QueueAudio(reinterpret_cast<const uint8*>(Samples.GetData()),Samples.Num()*sizeof(int16));
    }
    else if (!Loop.Recording.Num() && Sound->GetAvailableAudioByteCount()<KitchenFoley::Rate)
    {
        auto& Tail=Loop.Tail;
        KitchenFoley::FTake Water(1.18f,9107+int32(FMath::Fmod(World->GetTimeSeconds(),23.)*983.));
        Water.Simmer();
        // Retain the last 32 ms for an equal-power splice on the next refill.
        constexpr int32 Fade=KitchenFoley::Rate*32/1000;
        if (Start || Tail.Num()!=Fade) Tail.Init(0.f,Fade);
        const int32 Cut=Water.Wave.Num()-Fade;
        for (int32 I=0;I<Fade;++I)
        {
            const float U=float(I)/Fade;
            Water.Wave[I]=FMath::Sqrt(1.f-U)*Tail[I]+FMath::Sqrt(U)*Water.Wave[I];
            Tail[I]=Water.Wave[Cut+I];
        }
        Water.Wave.SetNum(Cut,EAllowShrinking::No);
        Water.Queue(Sound,.73f,true);
    }
    if (Start) return KitchenFoley::Emit(World,Sound,Gain,Room,{-90.,186.,101.});
    // Absolute gain keeps a pot started at the far doorway equally audible
    // on return. AdjustVolume would multiply by the initial spawn level.
    Voice->SetVolumeMultiplier(Gain);
    return Voice;
}

void Vectra::PlayLabelPeel(UWorld* World)
{
    PlayPeelAt(World,nullptr,FVector::ZeroVector);
}

UAudioComponent* Vectra::PlayPeelAt(UWorld* World,AActor* Office,const FVector& LocalPoint,FTimerHandle* Cleanup)
{
    if (!KitchenFoley::Available(World)) return nullptr;
    const float Gain=FxGain(World);
    if (Gain<=.001f) return nullptr;
    if(const auto* Master=StudioMaster(TEXT("LabelHD")))
    {
        KitchenFoley::FTake Peel(.45f,53021,KitchenFoley::RecordingRate);
        for(int32 I=0;I<FMath::Min(Peel.Wave.Num(),Master->Num());++I)
            Peel.Wave[I]=(*Master)[I]/32768.f;
        return Peel.Play(World,.17f*Gain,Office,LocalPoint,false,Cleanup);
    }
    KitchenFoley::FTake Paper(.45f,53021);
    Paper.Rustle(.004f,.052f,.21f,.08f,.44f);
    Paper.Rustle(.031f,.24f,.11f,.21f,.79f);
    for (int32 I=0;I<22;++I)
    {
        const float T=I/22.f;
        Paper.Rustle(.035f+.23f*T*(1.37f-.37f*T),.015f,.065f+.08f*T,.19f,.67f);
    }
    Paper.Rustle(.260f,.035f,.31f,.09f,.57f);
    Paper.Ring(.263f,388.f,241.f,.053f,.085f);
    Paper.Rustle(.31f,.092f,.102f,.06f,.36f);
    return Paper.Play(World,.30f*Gain,Office,LocalPoint,false,Cleanup);
}

void Vectra::PlayCourtImpact(UWorld* World,float Strength,ECourtSound Surface,AActor* Office,FVector LocalPoint)
{
    if (!KitchenFoley::Available(World) || Strength<=.01f) return;
    const float Gain=FxGain(World);
    if (Gain<=.001f) return;
    const float Power=FMath::Clamp(Strength,0.f,1.f);
    // Keep the cavity pitch mostly stable as the ball loses energy. Pressure
    // affects the initial slap and the short compression of the rubber skin.
    const int32 Take=FMath::RoundToInt(FMath::Fmod(World->GetTimeSeconds(),7.)*120.);
    KitchenFoley::FTake Ball(Surface==ECourtSound::Rim?.47f:.29f,3571+Take+int32(Surface)*703,KitchenFoley::RecordingRate);
    const float Offset=Ball.Random.FRandRange(-4.f,4.f);
    // Cache short contacts and mix before playback. A bounce or catch
    // still occupies just one voice, even when two surfaces are audible.
    struct FSurfaceTakes
    {
        TArray<float> Wire,Cord,Wood,Dribble,Palm,Net;
        FSurfaceTakes()
        {
            Vectra::CopyRecording(TEXT("Window"),Wire);
            Vectra::CopyRecording(TEXT("Cloth"),Cord);
            Vectra::CopyRecording(TEXT("Latch"),Wood);
            Vectra::CopyRecording(TEXT("Dribble"),Dribble);
            Vectra::CopyRecording(TEXT("Catch"),Palm);
            Vectra::CopyRecording(TEXT("Net"),Net);
        }
    };
    static const FSurfaceTakes Takes;
    // Keep the native 48 kHz net, board and hand detail throughout the impact.
    const auto Texture=[&](const TArray<float>& Data,float Skip,float At,float Length,float Level,float Speed,float Damping=1.f)
    {
        float T=Skip*KitchenFoley::RecordingRate;
        const int32 First=int32(At*Ball.PlaybackRate);
        if(T+2.f>=Data.Num() || Speed<=0.f) return;
        const int32 Available=int32((Data.Num()-2-T)/Speed);
        const int32 N=FMath::Min(Available,FMath::Min(int32(Length*Ball.PlaybackRate),Ball.Wave.Num()-First));
        float Low=0.f;
        for(int32 I=0;I<N;++I,T+=Speed)
        {
            const int32 J=int32(T);
            if(J+1>=Data.Num()) break;
            const float X=FMath::Lerp(Data[J],Data[J+1],T-J);
            Low+=.0372f*(X-Low);
            const float Edge=FMath::Min(1.f,FMath::Min(I*.005f,(N-1-I)*.002f));
            Ball.Wave[First+I]+=(X-Damping*Low)*Edge*Level;
        }
    };
    bool HasBody=false;
    if (Surface!=ECourtSound::Net && Surface!=ECourtSound::Throw)
    {
        // The slab sustains the ball's cavity response. A hand damps it quickly.
        static const TArray<int16>* const Impacts[]={
            StudioMaster(TEXT("BounceHD")),StudioMaster(TEXT("BounceHD1")),StudioMaster(TEXT("BounceHD2"))};
        static uint32 Strike=0;
        const auto* Master=Impacts[Strike++%3];
        if(!Master) Master=Impacts[0];
        static const TArray<int16> Fallback=[](){
            TArray<int16> PCM;
            if(Impacts[0])
            {
                UE_LOG(LogTemp,Display,TEXT("Court recording ready (48000 Hz)"));
                return PCM;
            }
            TArray<uint8> Bytes;
            if (FFileHelper::LoadFileToArray(Bytes,*(FPaths::ProjectContentDir()/TEXT("WorkshopAudio/Court.pcm"))) &&
                Bytes.Num()==12000)
            {
                PCM.SetNumUninitialized(6000);
                FMemory::Memcpy(PCM.GetData(),Bytes.GetData(),Bytes.Num());
                UE_LOG(LogTemp,Display,TEXT("Court recording ready (24000 Hz)"));
            }
            else UE_LOG(LogTemp,Warning,TEXT("Court recording missing, using procedural bounce"));
            return PCM;
        }();
        const auto& Recording=Master ? *Master : Fallback;
        if (Recording.Num())
        {
            HasBody=true;
            const bool Ground=Surface==ECourtSound::Ground;
            const bool Catch=Surface==ECourtSound::Gather;
            const float Speed=.964f+.044f*Power+.006f*Offset;
            const float Release=(Ground ? .118f+.119f*Power : Catch ? .066f : .115f)+Offset*.002f;
            const float Weight=Ground ? 1.f : Catch ? .48f : Surface==ECourtSound::Fence ? .26f : .54f;
            float Skin=0.f;
            for (int32 I=0;I<Ball.Wave.Num();++I)
            {
                const float T=I*Speed*(Master ? 1.f : .5f);
                const int32 J=int32(T);
                if (J+1>=Recording.Num()) break;
                const float X=FMath::Lerp(float(Recording[J]),float(Recording[J+1]),T-J)/32768.f;
                Skin+=(.09f+.61f*Power)*(X-Skin);
                const float Time=float(I)/Ball.PlaybackRate;
                Ball.Wave[I]=Skin*Weight*(1.f-FMath::SmoothStep(.024f,Release,Time));
            }
            if (Ground)
            {
                // Both attacks are about 15 ms into the source. Alternate
                // their weight rather than replaying two distinct bounces.
                if (Takes.Dribble.Num())
                {
                    const float Blend=Ball.Random.FRandRange(.16f,.44f)*(.53f+.47f*Power);
                    for (float& X:Ball.Wave) X*=1.f-.51f*Blend;
                    Texture(Takes.Dribble,0.f,.001f,Release,Blend,.99f+.009f*Offset,.61f);
                }
                // One short rubber strike at compression. Let the existing
                // cavity carry the note instead of hissing on every dribble.
                Ball.Rustle(.008f,.008f+.006f*Power,.038f*Power,.045f,.35f);
                Ball.Reflection(Ball.Random.FRandRange(.023f,.031f),.046f+.039f*Power);
                Ball.Reflection(.059f,.056f*Power);
                KitchenFoley::SetLevel(Ball.Wave,.069f,.434f);
                Ball.Play(World,.65f*Power*Gain,Office,LocalPoint,true);
                return;
            }
        }
    }
    if (Surface==ECourtSound::Net)
    {
        // Let the cords stretch first and release in uneven groups. The
        // close recording is nearly all treble, so lower it under the cloth.
        const float Release=Ball.Random.FRandRange(.079f,.102f);
        Texture(Takes.Net,.067f,.003f,.258f,.44f,.75f+.009f*Offset);
        Texture(Takes.Cord,.205f,.002f,.116f,.70f,.94f+.018f*Offset);
        Texture(Takes.Cord,.224f,Release,.154f,.53f,.73f-.011f*Offset);
        Ball.Rustle(.003f,.105f,Takes.Cord.Num() ? .032f : .18f,.067f,.35f);
        Ball.Rustle(Release,.163f,Takes.Cord.Num() ? .024f : .12f,.041f,.25f);
        for (float At=.018f;At<.205f;At+=Ball.Random.FRandRange(.014f,.033f))
            Ball.Rustle(At,.014f,.045f*(1.f-At*3.f),.09f,.47f);
    }
    else if (Surface==ECourtSound::Gather || Surface==ECourtSound::Throw)
    {
        const bool Catch=Surface==ECourtSound::Gather;
        if (Catch)
            Texture(Takes.Palm,0.f,.001f,.194f,Ball.Random.FRandRange(.46f,.79f),1.f+.012f*Offset,.38f);
        Texture(Takes.Cord,Catch ? .244f : .187f,.003f,Catch ? .102f : .137f,.41f,.83f+.014f*Offset);
        Ball.Rustle(.003f,Catch?.05f:.099f,.098f,.036f,.54f);
        Ball.Rustle(.023f,Catch?.11f:.088f,.072f,.089f,.31f);
        if (!HasBody) Ball.Ring(.004f,158.f+Offset,17.f,.132f,Catch?.093f:.031f);
    }
    else
    {
        if (!HasBody)
        {
            Ball.Rustle(.001f,.022f,.14f+.145f*Power,.057f,.65f);
            Ball.Rustle(.006f,.061f,.24f,.023f,.25f);
            Ball.Ring(.001f,104.f+Offset,41.f*Power,.094f,.159f);
            Ball.Ring(.004f,166.f+Offset,16.f*Power,.203f,.198f);
            Ball.Ring(.007f,274.f-Offset,8.f,.126f,.081f);
            Ball.Ring(.002f,488.f+Offset,55.f,.035f,.058f*Power);
        }
        if (Surface==ECourtSound::Board)
        {
            // The short first knock is at 80 ms. The centre of the source
            // is a quiet gap before a second, unrelated click.
            Texture(Takes.Wood,.067f,.001f,.110f,.36f,1.09f+.018f*Offset);
            Ball.Ring(.004f,228.f,4.f,.214f,.069f);
            Ball.Ring(.002f,587.f,8.f,.115f,.032f);
        }
        else if (Surface==ECourtSound::Rim)
        {
            Texture(Takes.Wire,.235f,.001f,.070f,.26f,.86f+.012f*Offset);
            Ball.Ring(.002f,644.f,5.f,.404f,.101f);
            Ball.Ring(.004f,1081.f,2.f,.34f,.056f);
            Ball.Ring(.006f,1809.f,4.f,.173f,.037f);
        }
        else if (Surface==ECourtSound::Fence)
        {
            float At=.002f;
            for (int32 I=0;I<5;++I)
            {
                const float Rattle=1.f/(1.f+I*.59f);
                Texture(Takes.Wire,.233f,At,.064f,.44f*Rattle,Ball.Random.FRandRange(.67f,1.08f));
                Ball.Rustle(At,.029f,.082f*Rattle,.22f,.66f);
                Ball.Ring(At,391.f+I*76.f,5.f,.084f,.029f*Rattle);
                At+=Ball.Random.FRandRange(.018f,.046f);
            }
        }
    }
    Ball.Reflection(.018f,.116f);
    Ball.Reflection(.043f,.083f);
    const bool Hand=Surface==ECourtSound::Gather || Surface==ECourtSound::Throw;
    KitchenFoley::SetLevel(Ball.Wave,Hand ? .020f : Surface==ECourtSound::Net ? .024f : .034f,.242f);
    Ball.Play(World,Power*Gain,Office,LocalPoint,true);
}

UAudioComponent* Vectra::PlayFridgeCue(UWorld* World,EFridgeCue Cue,AActor* Room)
{
    if (!KitchenFoley::Available(World)) return nullptr;
    const float Gain=FxGain(World);
    if (Gain<=.001f) return nullptr;
    using E=EFridgeCue;
    const bool Serving=Cue==E::FillBowl;
    const float Duration=Cue==E::Juice ? .63f : Cue==E::Apple ? .46f : Serving ? .53f : .25f;
    const int32 Seed=11309+int32(Cue)*719+int32(FMath::Fmod(World->GetTimeSeconds(),1.)*193.);
    KitchenFoley::FTake S(Duration,Seed,KitchenFoley::RecordingRate);
    float Level=.011f;
    FVector Point(-84.,168.,67.25);
    if (Cue==E::Apple)
    {
        // Rotate independently of other food. Keep the B bite for older banks.
        static const TCHAR* const Takes[]={TEXT("BiteFirst"),TEXT("BiteA"),TEXT("BiteB"),TEXT("BiteC")};
        static TWeakObjectPtr<UWorld> BiteWorld;
        static int32 NextBite=0;
        if (BiteWorld.Get()!=World) { BiteWorld=World; NextBite=0; }
        if (S.Layer(Takes[NextBite],.002f,.455f,1.f))
        {
            NextBite=(NextBite+1)%4;
            KitchenFoley::PotTone(S.Wave);
            if (KitchenFoley::SetLevel(S.Wave,.014f,.158f))
                return S.Play(World,Gain,nullptr,Point);
        }
        // Separate the skin breaking, the jaw closing and a smaller bite.
        // Short clusters leave space between fractures at the original gain.
        Room=nullptr;
        S.Layer(TEXT("Bag"),.005f,.091f,.46f,.83f);
        S.Layer(TEXT("Cloth"),.041f,.155f,.43f,.90f);
        const auto Bite=[&S](float At, float Scale, int32 Count)
        {
            S.Ring(At,311.f,135.f,.073f,.083f*Scale);
            S.Rustle(At,.039f,.125f*Scale,.018f,.125f);
            for (int32 I=0;I<Count;++I)
            {
                const float Force=Scale*S.Random.FRandRange(.46f,1.f);
                const float T=At+S.Random.FRandRange(.001f,.041f);
                S.Rustle(T,S.Random.FRandRange(.003f,.011f),.20f*Force,.042f,.29f);
                S.Ring(T,S.Random.FRandRange(715.f,2650.f),304.f,.011f,.064f*Force);
            }
        };
        Bite(.009f,1.f,11);
        Bite(S.Random.FRandRange(.058f,.081f),.69f,7);
        Bite(S.Random.FRandRange(.123f,.159f),.41f,4);
        const float Chew=S.Random.FRandRange(.227f,.275f);
        S.Layer(TEXT("Cloth"),Chew,.141f,.28f,.73f);
        Bite(Chew,.43f,5);
        Level=.014f;
    }
    else if (Cue==E::Juice)
    {
        // The narrow neck admits air in two gulps beneath the actual sip.
        Room=nullptr;
        if(!S.Layer(TEXT("Sip"),.014f,.55f,.52f,.93f))
            S.Water(.04f,.21f,.49f,false);
        S.Layer(TEXT("Pour"),.047f,.28f,.42f,.82f);
        S.Ring(.092f,276.f,-120.f,.114f,.067f);
        S.Ring(.232f,309.f,-146.f,.092f,.042f);
        S.Ring(.388f,186.f,81.f,.094f,.037f);
        Level=.014f;
    }
    else if(Serving)
    {
        // Localize the meal at the bowl, separate from the shelf contact.
        Point={462.,242.,-8.};
        S.Layer(TEXT("Dish"),.014f,.192f,.52f,.91f);
        S.Layer(TEXT("Beans"),.072f,.271f,.28f,.58f);
        for(float T=.066f;T<.356f;T+=S.Random.FRandRange(.009f,.046f))
        {
            S.Ring(T,S.Random.FRandRange(290.f,630.f),52.f,.044f,.041f);
            S.Rustle(T,.029f,.118f,.038f,.26f);
        }
        Level=.015f;
    }
    else
    {
        // The previous Tin recording is sustained broadband hiss. Use
        // shelf friction and the damped rim of a full can instead.
        const bool Placing=Cue==E::ReturnTin;
        const float Touch=Placing ? .056f : .007f;
        S.Layer(TEXT("Cloth"),Placing ? .005f : .036f,.137f,.34f,.74f);
        S.Layer(TEXT("Dish"),Touch,.149f,Placing ? .52f : .32f,1.17f);
        S.Ring(Touch,417.f,24.f,.102f,.047f);
        S.Ring(Touch+.004f,1482.f,41.f,.069f,.027f);
        Level=Placing ? .013f : .010f;
    }
    KitchenFoley::PotTone(S.Wave);
    if(!KitchenFoley::SetLevel(S.Wave,Level,.158f)) return nullptr;
    return S.Play(World,Gain,Room,Point);
}

UAudioComponent* Vectra::PlayKitchenCue(UWorld* World,EKitchenCue Cue,float Gain,AActor* Room,int32 Cabinet,FTimerHandle* Cleanup,bool OnTray)
{
    if (!KitchenFoley::Available(World) || Gain<=.01f) return nullptr;
    Gain*=FxGain(World);
    if (Gain<=.001f) return nullptr;
    using E=EKitchenCue;
    FCoffeeProfile Extraction;
    if (Cue==E::Pour) Extraction.SetCode(Cabinet);
    // Generate the full pump and water bed at the selected duration. Leave
    // enough headroom in the cleanup timer when the machine pitches down.
    const float Flow=Cue==E::Pour && Extraction.Code() ? float(Extraction.Duration())*Extraction.PumpPitch()/1.6f : 1.f;
    const float Duration=Cue==E::FillPan ? 2.29f : Cue==E::FillCup || Cue==E::FillTank ? 1.94f :
        Cue==E::Pour ? 1.60f*Flow : Cue==E::Grinder || Cue==E::Boil ? 1.85f :
        Cue==E::Eat ? 1.77f : Cue==E::SetDown || Cue==E::StickDown ? .18f :
        Cue==E::FillCan ? 1.86f : Cue==E::CanDown ? .23f : Cue==E::Egg ? .28f : .79f;
    FVector Source(5.,169.,101.);
    if (OnTray) Source=FKitchen::Tray();
    else if (Cue==E::FillCup || Cue==E::FillPan || Cue==E::FillTank || Cue==E::FillCan) Source={-38.,189.,95.};
    else if (Cue==E::CanDown) Source=FKitchen::CanHome();
    else if (Cue==E::PanDown || Cue==E::Noodles || Cue==E::Boil || Cue==E::Egg) Source={-90.,186.,101.};
    else if (Cue==E::StickDown) Source={-76.,170.,94.84};
    else if (Cue==E::Cupboard || Cue==E::CloseCupboard) Source={Cabinet ? -92. : -2.,180.,168.};
    else if (Cue==E::Grinder || Cue==E::Beans) Source={5.,184.6,126.9};
    else if (Cue==E::Tank) Source={-11.48,181.,104.};
    else if (Cue==E::Sip || Cue==E::Eat || Cue==E::Tear || Cue==E::Bag) Room=nullptr;

    const int32 Variant=int32(FMath::Fmod(World->GetTimeSeconds(),1.)*7.);
    const int32 Seed=8109+int32(Cue)*511+Variant*31;
    // A missing coffee stem falls back to the full old pair rather than
    // playing a partial mix under the original machine.
    {
        KitchenFoley::FTake Recorded(Duration,Seed,KitchenFoley::RecordingRate);
        // The existing selector is the cabinet side for doors and the
        // zero-based sip or bite within a serving for close food actions.
        if (Recorded.MixRecording(Cue,Cabinet)) return Recorded.Play(World,Gain,Room,Source,false,Cleanup);
    }
    // The original 24 kHz take stays available per missing or invalid key.
    KitchenFoley::FTake S(Duration,Seed);
    switch (Cue)
    {
    case E::CanDown:
        S.Rustle(.004f,.058f,.164f,.021f,.28f);
        S.Ring(.006f,246.f,64.f,.118f,.097f);
        S.Ring(.028f,632.f,31.f,.149f,.065f);
        S.Ring(.039f,1064.f,8.f,.093f,.032f);
        break;
    case E::PanDown:
        S.Rustle(.003f,.063f,.187f,.028f,.31f);
        S.Ring(.004f,189.f,22.f,.172f,.085f);
        S.Ring(.006f,704.f,5.f,.24f,.043f);
        S.Ring(.026f,1116.f,12.f,.126f,.022f);
        break;
    case E::StickDown:
        S.Rustle(.001f,.043f,.14f,.071f,.41f);
        S.Ring(.003f,827.f,9.f,.121f,.042f);
        S.Ring(.029f,714.f,8.f,.101f,.031f);
        break;
    case E::SetDown:
        S.Rustle(.004f,.038f,.21f,.027f,.43f);
        S.Ring(.006f,768.f,9.f,.121f,.044f);
        S.Ring(.009f,1441.f,12.f,.096f,.023f);
        break;
    case E::Cupboard: case E::CloseCupboard:
        S.Rustle(.01f,.313f,.13f,.015f,.227f);
        S.Ring(.331f,213.f,18.f,.081f,.08f);
        S.Rustle(.329f,.037f,.098f,.043f,.47f);
        break;
    case E::Tank:
        S.Rustle(.009f,.089f,.16f,.032f,.34f);
        S.Rustle(.068f,.016f,.213f,.083f,.55f);
        S.Ring(.067f,262.f,44.f,.101f,.084f);
        S.Ring(.072f,721.f,13.f,.064f,.043f);
        S.Rustle(.124f,.021f,.14f,.063f,.45f);
        S.Ring(.128f,461.f,17.f,.061f,.061f);
        break;
    case E::Bag:
        S.Foil(.007f,.127f,.87f);
        S.Foil(.149f,.178f,.68f);
        break;
    case E::Tear:
        S.Foil(.004f,.101f,.74f);
        S.Rustle(.095f,.021f,.23f,.075f,.72f);
        S.Rustle(.099f,.25f,.111f,.16f,.67f);
        for (int32 I=0;I<26;++I)
        {
            const float U=I/25.f;
            S.Rustle(.094f+.261f*U*(1.33f-.33f*U),.014f,
                S.Random.FRandRange(.102f,.205f),.084f,.75f);
        }
        S.Foil(.361f,.099f,.58f);
        break;
    case E::Beans:
        S.Beans();
        break;
    case E::Grinder:
        S.Grinder();
        break;
    case E::Boil:
        S.Rustle(.015f,1.73f,.124f,.021f,.209f);
        S.Water(.414f,1.21f,.39f,false);
        for (float T=.115f;T<1.678f;T+=S.Random.FRandRange(.026f,.128f)*(1.f-.45f*T))
        {
            const float Pitch=S.Random.FRandRange(258.f,643.f);
            S.Ring(T,Pitch,-.39f*Pitch,.049f,.024f+.013f*T);
            S.Rustle(T,.024f,.052f+.026f*T,.069f,.44f);
        }
        break;
    case E::Egg:
        S.Water(.018f,.081f,.30f,false);
        S.Water(.158f,.072f,.22f,false);
        break;
    case E::Noodles:
        S.Foil(.002f,.109f,.68f);
        S.Rustle(.061f,.081f,.145f,.17f,.54f);
        S.Ring(.134f,123.f,109.f,.151f,.096f);
        S.Rustle(.137f,.069f,.186f,.028f,.41f);
        S.Water(.155f,.214f,1.14f,false);
        S.Water(.29f,.381f,.51f,false);
        break;
    case E::Sip:
        S.Rustle(.021f,.18f,.127f,.044f,.308f);
        S.Rustle(.077f,.241f,.142f,.039f,.222f);
        S.Water(.147f,.122f,.33f,false);
        S.Ring(.313f,179.f,72.f,.101f,.042f);
        break;
    case E::Eat:
        // Sticks touch porcelain, two uneven pulls, then a quiet swallow.
        S.Rustle(.009f,.028f,.134f,.085f,.49f);
        S.Ring(.012f,813.f,11.f,.124f,.082f);
        S.Ring(.036f,1331.f,29.f,.094f,.058f);
        S.Rustle(.63f,.218f,.128f,.062f,.31f);
        S.Rustle(.87f,.148f,.143f,.039f,.26f);
        for (float T=.643f;T<.984f;T+=S.Random.FRandRange(.022f,.061f))
            S.Ring(T,S.Random.FRandRange(295.f,581.f),-113.f,.036f,S.Random.FRandRange(.021f,.046f));
        S.Rustle(1.028f,.112f,.142f,.021f,.192f);
        S.Ring(1.039f,141.f,121.f,.123f,.065f);
        S.Ring(1.091f,226.f,-81.f,.079f,.043f);
        break;
    case E::Pour:
        S.Rustle(.007f,1.481f*Flow,.074f,.023f,.112f);
        for (float T=.004f;T<1.316f*Flow;T+=S.Random.FRandRange(.020f,.021f))
            S.Ring(T,147.f,11.f,.047f,.029f);
        // Keep the existing pump and final drips. The liquid layer follows
        // the same duration and sample clock as the brewing profile.
        {
            static const TCHAR* const Coffee[]={TEXT("CremaA"),TEXT("CremaB"),TEXT("CremaC")};
            static int32 NextPour=0;
            TArray<float> Liquid;
            const bool Recorded=Vectra::CopyRecording(Coffee[NextPour],Liquid) && Liquid.Num()>96;
            // Two extractions can start in the same fraction of a second.
            // Vary only the liquid after the pump has been synthesized.
            if (Recorded) S.Random.Initialize(Seed+104729*(NextPour+1));
            S.Water(.108f,1.428f*Flow-.108f,Recorded ? .59f : .82f,true);
            if (Recorded)
            {
                NextPour=(NextPour+1)%3;
                const int32 Start=FMath::RoundToInt(.108f*KitchenFoley::Rate);
                const int32 End=FMath::Min(S.Wave.Num(),FMath::RoundToInt(1.428f*Flow*KitchenFoley::Rate));
                for (int32 I=Start; I<End; ++I)
                {
                    const float P=float(I-Start)*(Liquid.Num()-2)/float(End-Start);
                    const int32 J=int32(P);
                    const float Edge=FMath::Min(1.f,FMath::Min(I-Start,End-1-I)/420.f);
                    S.Wave[I]+=.088f*Edge*FMath::Lerp(Liquid[J],Liquid[J+1],P-J);
                }
            }
        }
        S.Ring(1.44f*Flow,994.f,-223.f,.067f,.039f);
        S.Ring(1.524f*Flow,1218.f,-302.f,.061f,.032f);
        break;
    case E::FillCup: case E::FillPan: case E::FillTank: case E::FillCan:
        S.Faucet(Cue==E::FillPan ? 2.f : Cue==E::FillCan ? 1.57f : 1.65f,
            Cue==E::FillCup,Cue==E::FillTank,Cue==E::FillCan);
        break;
    }
    S.Reflection(.015f,.12f);
    S.Reflection(.037f,.071f);
    return S.Play(World,.67f*Gain,Room,Source,false,Cleanup);
}
