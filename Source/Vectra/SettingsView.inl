// Included before any walking or station input in AVectraLab::DrawHUD.
if (bSettings)
{
    const FLinearColor Raised(.044f,.057f,.062f), Lit=Swatch(0x263527);
    const FLinearColor Rail(.16f,.19f,.20f);
    const FLinearColor IconGround(.034f,.059f,.021f), SettingsText(.94f,.96f,.93f);
    const auto StrokeUI = [&](float X,float Y,float X1,float Y1,FLinearColor C,float Weight=2.f)
    {
        DrawLine(Left+X*Scale,Top+Y*Scale,Left+X1*Scale,Top+Y1*Scale,C,FMath::Max(1.f,Weight*Scale));
    };
    const auto Keycap = [&](float X,float Y,float W,const TCHAR* Key,bool Active=false)
    {
        Round(X,Y+1.5f,W,28,5,StudioInk.CopyWithNewOpacity(.92f));
        Round(X-.75f,Y-.75f,W+1.5f,29.5f,5.5f,Active ? StudioLime.CopyWithNewOpacity(.72f) : StudioRule);
        Round(X,Y,W,28,5,Active ? Lit : Swatch(0x1C282B));
        Round(X+4,Y+1,W-8,1,.5f,StudioWhite.CopyWithNewOpacity(.14f));
        Text(Key,X+W*.5f,Y+5,18,Active ? StudioLime : SettingsText,.5f,true,W-8);
    };
    const auto Outline = [&](float X,float Y,float W,float H,float R,FLinearColor Edge,FLinearColor Fill)
    {
        Round(X,Y,W,H,R,Edge);
        Round(X+2,Y+2,W-4,H-4,R-2,Fill);
    };

    const bool ExitHot=Over(1289,132,53,52);
    const bool DoneHot=Over(1124,713,202,52);
    const bool CapturingKey=bSettingsKeys && Walker->Bindings.Waiting();
    if (CapturingKey && Click && (ExitHot || DoneHot))
    {
        Walker->Bindings.Cancel();
        return;
    }
    if (Click && (ExitHot || DoneHot)) { ToggleSettings(); return; }
    const auto StopAudioPreview=[&]()
    {
        if (AudioPreview.IsValid()) AudioPreview->Stop();
        AudioPreview.Reset();
    };
    const bool PrefHot=Over(510,116,212,88);
    const bool AudioHot=Over(730,116,138,88);
    const bool KeysHot=Over(876,116,181,88);
    const bool GraphicsHot=Over(1065,116,187,88);
    const bool OpenAudio=Pressed(EKeys::A) || (Click && AudioHot);
    const bool OpenControls=Pressed(EKeys::K) || (Click && KeysHot);
    const bool OpenGraphics=Pressed(EKeys::G) || (Click && GraphicsHot);
    if (!CapturingKey && (Pressed(EKeys::P) || (Click && PrefHot) || OpenAudio || OpenControls || OpenGraphics))
    {
        Walker->Bindings.Notice.Reset();
        Walker->Bindings.bReference=false;
        if (AudioDrag!=INDEX_NONE) SavePreferences();
        StopAudioPreview();
        AudioDrag=INDEX_NONE;
        bMusicDrag=bSpeedDrag=false;
        bSettingsGraphics=OpenGraphics;
        bSettingsKeys=!OpenGraphics && OpenControls;
        bSettingsAudio=!OpenGraphics && !OpenControls && OpenAudio;
    }

    // One desktop window with an inset title strip and a common exit action.
    Box(-Left/Scale,-Top/Scale,Canvas->SizeX/Scale,Canvas->SizeY/Scale,FLinearColor(.001f,.003f,.005f,.72f));
    {
        VectraUI::FCanvasFill ModalShadow(160);
        ModalShadow.SoftRect(Left+228.f*Scale,Top+115.f*Scale,1144.f*Scale,680.f*Scale,16.f*Scale,
            StudioInk.CopyWithNewOpacity(.48f),14.f*Scale,18.f*Scale);
        ModalShadow.Flush(Canvas);
    }
    Round(227,109,1146,682,15,StudioRule);
    Round(229,111,1142,678,13,StudioPanel);
    Round(229,111,1142,94,13,StudioInk);
    Box(229,190,1142,15,StudioInk);
    Round(246,112,1108,1.2f,.5f,StudioWhite.CopyWithNewOpacity(.12f));
    Box(229,204,1142,1,StudioRule);
    // Studio branding stays outside the player-owned desktop.
    FStudioUI ShellUI(Canvas,Left,Top,Scale);
    ShellUI.Logo(265,133,49,true);
    ShellUI.Type(TEXT("SETTINGS"),330,157,33,StudioWhite,700);
    const auto PageLabel = [&](float X,float W,const TCHAR* Title,const TCHAR* Key,bool Active,bool Hot)
    {
        if (Hot) Round(X,132,W,52,7,Raised);
        ShellUI.Type(Title,X+16,158,22,Active || Hot ? StudioWhite : StudioMuted,600,0,W-74);
        Keycap(X+W-53,144,30,Key,Active);
        if (Active) Box(X+15,201,W-30,4,StudioLime);
    };
    PageLabel(510,212,TEXT("Preferences"),TEXT("P"),!bSettingsKeys && !bSettingsGraphics && !bSettingsAudio,PrefHot);
    PageLabel(730,138,TEXT("Audio"),TEXT("A"),bSettingsAudio,AudioHot);
    PageLabel(876,181,TEXT("Controls"),TEXT("K"),bSettingsKeys,KeysHot);
    PageLabel(1065,187,TEXT("Graphics"),TEXT("G"),bSettingsGraphics,GraphicsHot);
    if (ExitHot) Round(1289,132,53,52,7,Raised);
    StrokeUI(1307,150,1323,166,ExitHot ? StudioLime : MutedUI,2.5f);
    StrokeUI(1323,150,1307,166,ExitHot ? StudioLime : MutedUI,2.5f);
    Box(229,688,1142,1,StudioRule);
    Round(1124,713,202,52,8,DoneHot ? StudioWhite : StudioLime);
    Text(CapturingKey ? TEXT("Cancel") : bTitle ? TEXT("Back") : TEXT("Resume"),1151,727,23,StudioInk,0,true);
    Round(1249,724,58,30,5,StudioInk.CopyWithNewOpacity(.14f));
    Text(TEXT("Esc"),1278,729,19,StudioInk,.5f,true);

    if (bSettingsAudio)
    {
        struct FMixChannel
        {
            const TCHAR* Label;
            const TCHAR* Detail;
            const TCHAR* Example;
            float (*Read)(UWorld*);
            void (*Set)(UWorld*,float);
        };
        static constexpr FMixChannel Channels[]={
            {TEXT("Effects"),TEXT("Footsteps, tools and kitchen sounds"),TEXT("Footstep on wood"),
                Vectra::FxGain,Vectra::SetFxGain},
            {TEXT("Environment"),TEXT("Wind, rain and room ambience"),TEXT("Wind through leaves"),
                Vectra::AmbienceGain,Vectra::SetAmbienceGain},
            {TEXT("Interface"),TEXT("Menus, build rewards, messages and doorbell"),TEXT("Menu confirmation"),
                Vectra::NoticeGain,Vectra::SetNoticeGain},
            {TEXT("Dialogue"),TEXT("Characters, calls and voice messages"),TEXT("Sam in the garage"),
                Vectra::DialogueGain54,Vectra::SetDialogueGain54},
            {TEXT("Machinery"),TEXT("Test rig, hot air and garage equipment"),TEXT("Fan bearing"),
                Vectra::MachineGain54,Vectra::SetMachineGain54},
            {TEXT("Entertainment"),TEXT("Television, radio and music"),TEXT("Local radio spot"),
                Vectra::MediaGain54,Vectra::SetMediaGain54}
        };
        constexpr int32 ChannelCount=UE_ARRAY_COUNT(Channels);
        const bool MasterHot=Over(978,248,326,58);
        if (Pressed(EKeys::M) || (Click && MasterHot))
        {
            bMuted=!bMuted;
            SavePreferences();
            StopAudioPreview();
        }

        // Only a press on the rail owns the drag. Retain that row while the
        // pointer crosses other sliders. The existing settings close path
        // flushes preferences even if Esc interrupts the gesture.
        bool AudioHeld=Down54(EKeys::LeftMouseButton);
#if !UE_BUILD_SHIPPING
        if (bTestPointer) AudioHeld=bTestHeld;
#endif
        const auto Midline=[](int32 I){return 325.f+137.f*(I%3);};
        constexpr float RailStart=342.f,RailWidth=496.f;
        const int32 PriorChannel=AudioRow;
        const bool Flip54=Over(980,541,320,70);
        if((Click && Flip54) || Pressed(EKeys::PageDown) || Pressed(EKeys::PageUp))
        {
            AudioRow=(AudioRow+3)%ChannelCount;
            StopAudioPreview();
        }
        if (Click)
        {
            AudioDrag=INDEX_NONE;
            for (int32 I=AudioRow/3*3;I<ChannelCount && I/3==AudioRow/3;++I)
            {
                const float Y=Midline(I);
                if (Over(259,Y-86,662,117)) AudioRow=I;
                if (Over(RailStart-12,Y-22,RailWidth+24,44)) AudioDrag=I;
            }
        }
        if (AudioDrag==INDEX_NONE && !Click)
        {
            const int32 Move=int32(Pressed(EKeys::Down) || Pressed(EKeys::Tab))-int32(Pressed(EKeys::Up));
            AudioRow=(AudioRow+ChannelCount+Move)%ChannelCount;
        }
        if (AudioDrag!=INDEX_NONE) AudioRow=AudioDrag;
        if (PriorChannel!=AudioRow) StopAudioPreview();
        const auto& Channel=Channels[AudioRow];
        const float ActiveY=Midline(AudioRow);
        int32 Current=FMath::RoundToInt(Channel.Read(GetWorld())*100.f);
        int32 Requested=Current;
        if (AudioDrag!=INDEX_NONE)
        {
            if (Mouse && (AudioHeld || Click || PlayerOwner->WasInputKeyJustReleased(EKeys::LeftMouseButton)))
                Requested=FMath::RoundToInt(100.f*FMath::Clamp((MX-RailStart)/RailWidth,0.f,1.f));
        }
        else if (Pressed(EKeys::Home)) Requested=0;
        else if (Pressed(EKeys::End)) Requested=100;
        else
        {
            const int32 Step=int32(Pressed(EKeys::Right) || (Click && Over(863,ActiveY-22,44,44)))-
                int32(Pressed(EKeys::Left) || (Click && Over(273,ActiveY-22,44,44)));
            const bool Fine=PlayerOwner->IsInputKeyDown(EKeys::LeftShift) || PlayerOwner->IsInputKeyDown(EKeys::RightShift);
            Requested=FMath::Clamp(Current+(Fine ? 1 : 5)*Step,0,100);
        }
        if (Requested!=Current)
        {
            StopAudioPreview();
            Channel.Set(GetWorld(),Requested/100.f);
            Current=Requested;
        }
        if (AudioDrag!=INDEX_NONE && (!Mouse || !AudioHeld))
        {
            AudioDrag=INDEX_NONE;
            SavePreferences();
        }

        for (int32 I=AudioRow/3*3;I<ChannelCount && I/3==AudioRow/3;++I)
        {
            const float Y=Midline(I);
            const auto& Bus=Channels[I];
            const int32 Value=FMath::RoundToInt(Bus.Read(GetWorld())*100.f);
            const bool Selected=I==AudioRow;
            const bool Hot=Over(259,Y-86,662,117) && AudioDrag==INDEX_NONE;
            if (Selected || Hot) Round(259,Y-86,662,117,6,Selected ? StudioPanel : Raised);
            if (Selected) ShellUI.Rect(259,Y-79,4,103,StudioLime);
            ShellUI.Type(Bus.Label,280,Y-63,25,StudioWhite,700);
            ShellUI.Body(Bus.Detail,280,Y-34,19,StudioMuted,0,481);
            const FLinearColor Tone=bMuted || Value==0 ? StudioMuted : Selected ? StudioLime : StudioWhite;
            ShellUI.Type(FString::Printf(TEXT("%d%%"),Value),902,Y-60,26,Tone,600,1);
            if (!Value) ShellUI.Type(TEXT("OFF"),902,Y-34,16,StudioMuted,600,1);
            for (int32 Side=0;Side<2;++Side)
            {
                const float X=Side ? 863.f : 273.f;
                const bool Available=Side ? Value<100 : Value>0;
                const bool Highlight=Available && Over(X,Y-22,44,44) && AudioDrag==INDEX_NONE;
                Round(X,Y-22,44,44,6,Highlight ? Lit : Graphite);
                const FLinearColor Mark=Available ? (Highlight ? StudioLime : StudioWhite) : Rail;
                ShellUI.Rect(X+14,Y-1,16,2,Mark);
                if (Side) ShellUI.Rect(X+21,Y-8,2,16,Mark);
            }
            const float Fill=RailWidth*Value/100.f;
            Round(RailStart,Y-3,RailWidth,6,3,Rail);
            if (Value>0) Round(RailStart,Y-3,Fill,6,3,Tone);
            const float Thumb=RailStart+Fill;
            Round(Thumb-11,Y-11,22,22,11,StudioWhite);
            if (Selected) Round(Thumb-6,Y-6,12,12,6,StudioInk);
        }

        ShellUI.Field(954,239,372,391,StudioRule,Graphite,false);
        if (MasterHot) Round(978,248,326,58,6,Raised);
        ShellUI.Type(TEXT("Game sound"),991,277,22,StudioWhite,600);
        Keycap(1142,263,34,TEXT("M"),MasterHot);
        ShellUI.Type(bMuted ? TEXT("Off") : TEXT("On"),1226,277,19,bMuted ? WarnAmber : StudioLime,600,1);
        Round(1238,261,60,32,16,bMuted ? Rail : StudioLime);
        Round(bMuted ? 1242 : 1270,265,24,24,12,bMuted ? StudioWhite : StudioInk);
        ShellUI.Body(bMuted ? TEXT("All sound is muted. Levels are kept.") : TEXT("Includes music and the home radio."),
                     990,322,19,bMuted ? WarnAmber : StudioMuted,0,308);
        ShellUI.Rect(980,351,320,1,StudioRule);
        ShellUI.Type(TEXT("PREVIEW"),990,382,17,StudioMuted);
        ShellUI.Body(Channel.Example,990,413,23,StudioWhite,0,308);
        const bool Audible=!bMuted && Current>0 && GetWorld()->AllowAudioPlayback();
        const bool PreviewHot=Audible && Over(980,439,320,54);
        // The wind bed outlasts the two short one-shots. Keep it interruptible.
        const auto PreviewRunning=[&](){ return AudioPreview.IsValid() && AudioPreview->IsPlaying(); };
        if (Audible && AudioDrag==INDEX_NONE && ((Click && PreviewHot) || Pressed(EKeys::SpaceBar)))
        {
            if (PreviewRunning()) StopAudioPreview();
            else if (AudioRow==0) Vectra::PlayStep(GetWorld(),Vectra::EFooting::Wood,false,0);
            else if (AudioRow==1) AudioPreview=Vectra::PlayLeafWind(GetWorld(),1.f);
            else if(AudioRow==2) Vectra::PlayStudioCue(GetWorld(),true);
            else AudioPreview=Vectra::Cast54::SampleBus(GetWorld(),AudioRow,Channel.Read(GetWorld()));
        }
        Round(980,439,320,54,6,PreviewHot ? Lit : Raised);
        const TCHAR* Action=Audible ? (PreviewRunning() ? TEXT("Stop sample") : TEXT("Play sample")) :
            bMuted ? TEXT("Turn on game sound to play") :
            Current==0 ? TEXT("Raise this level to play") : TEXT("Audio unavailable");
        ShellUI.Type(Action,994,466,19,Audible ? StudioWhite : StudioMuted,600,0,Audible ? 203 : 290);
        if (Audible) Keycap(1212,452,75,TEXT("Space"),PreviewHot);
        ShellUI.Rect(980,521,320,1,StudioRule);
        Round(980,541,320,70,6,Flip54 ? Lit : Raised);
        ShellUI.Type(AudioRow<3 ? TEXT("Voices, machines and media") : TEXT("Effects, room and interface"),
            991,562,20,StudioWhite,600,0,290);
        ShellUI.Body(AudioRow<3 ? TEXT("Next levels    1 / 2    >") : TEXT("<    Previous levels    2 / 2"),991,590,18,StudioLime);
        ShellUI.Body(TEXT("Up / Down selects a level. Left / Right adjusts by 5%. Shift for 1%. Home / End for 0 / 100%."),
                     273,658,18,StudioMuted,0,1040);
        const bool ToneHot46=Over(262,708,380,58);
        if(AudioDrag==INDEX_NONE && (Pressed(EKeys::T) || (ToneHot46 && Click)))
        {
            bRoomTone46=!bRoomTone46;
            SavePreferences();
        }
        if(ToneHot46) Round(262,708,380,58,6,Raised);
        Keycap(276,722,34,TEXT("T"),ToneHot46);
        ShellUI.Type(TEXT("Room tone"),326,737,20,StudioWhite,600);
        ShellUI.Type(bRoomTone46 ? TEXT("On") : TEXT("Off"),618,737,19,bRoomTone46 ? StudioLime : StudioMuted,600,1);
        ShellUI.Body(TEXT("Keeps weather, fans and appliances audible."),663,737,17,StudioMuted,0,438);
        return;
    }

    if (bSettingsGraphics)
    {
        bMusicDrag=bSpeedDrag=false;
        struct FLine
        {
            const TCHAR* Label;
            int32 Count;
            const TCHAR* Choices[6];
            const TCHAR* Tip;
            const TCHAR* Detail;
        };
        // The first page retains the original pointer positions and the
        // eight-row keyboard loop. Page selection is local to Settings.
        static constexpr FLine Lines[]={
            {TEXT("Preset"),6,{TEXT("Performance"),TEXT("Balanced"),TEXT("Studio"),TEXT("Quality"),TEXT("Ultra"),TEXT("Cinematic")},
                TEXT("Tune individual options below"),TEXT("or start from a preset.")},
            {TEXT("Render scale"),4,{TEXT("50%"),TEXT("67%"),TEXT("83%"),TEXT("100%")},
                TEXT("Scale affects the world only."),TEXT("Text stays at output resolution.")},
            {TEXT("FPS limit"),5,{TEXT("60"),TEXT("90"),TEXT("100"),TEXT("120"),TEXT("Unlimited")},
                TEXT("100 FPS allows 10 ms per frame."),TEXT("Actual FPS depends on load.")},
            {TEXT("Shadows"),3,{TEXT("Low"),TEXT("Medium"),TEXT("High")},
                TEXT("Lower shadow detail to reduce"),TEXT("the cost of outdoor lighting.")},
            {TEXT("Reflections"),4,{TEXT("Off"),TEXT("Screen space"),TEXT("Lumen"),TEXT("Lumen+")},
                TEXT("Screen space reflects only"),TEXT("what the camera can see.")},
            {TEXT("Indirect light"),4,{TEXT("Off"),TEXT("Ambient"),TEXT("Lumen"),TEXT("Lumen+")},
                TEXT("Ambient adds contact shading."),TEXT("Lumen adds bounced light.")},
            {TEXT("FPS counter"),2,{TEXT("Off"),TEXT("On")},
                TEXT("Shows measured game FPS."),TEXT("The bench simulates a product.")},
            {TEXT("NVIDIA Reflex"),3,{TEXT("Off"),TEXT("On"),TEXT("On + Boost")},
                TEXT("Reflex can lower input latency."),TEXT("Boost can increase power use.")},

            {TEXT("Window"),6,{TEXT("Borderless"),TEXT("1280 x 720"),TEXT("1600 x 900"),TEXT("1920 x 1080"),TEXT("2560 x 1440"),TEXT("3840 x 2160")},
                TEXT("Borderless uses the desktop."),TEXT("Other sizes run in a window.")},
            {TEXT("VSync"),2,{TEXT("Off"),TEXT("On")},
                TEXT("Sync with the display to avoid"),TEXT("tearing. May increase latency.")},
            {TEXT("Anti-aliasing"),3,{TEXT("Auto"),TEXT("TAA"),TEXT("TSR")},
                TEXT("Auto uses TAA at native Quality"),TEXT("and TSR when upscaling.")},
            {TEXT("Textures"),3,{TEXT("Low"),TEXT("Medium"),TEXT("Full")},
                TEXT("Lower levels sample coarser"),TEXT("texture detail across surfaces.")},
            {TEXT("Anisotropy"),4,{TEXT("2x"),TEXT("4x"),TEXT("8x"),TEXT("16x")},
                TEXT("Sharper textures at low angles,"),TEXT("especially floors and paving.")},
            {TEXT("Foliage"),3,{TEXT("Light"),TEXT("Medium"),TEXT("Dense")},
                TEXT("Adjust extra leaves and grass."),TEXT("The tree structure stays intact.")},
            {TEXT("Sky detail"),4,{TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Ultra")},
                TEXT("More atmospheric samples can"),TEXT("smooth gradients near the sun.")},
            {TEXT("Effects"),4,{TEXT("Low"),TEXT("Medium"),TEXT("High"),TEXT("Ultra")},
                TEXT("Low removes bloom. High and"),TEXT("Ultra raise TSR history detail.")},

            {TEXT("Walking FOV"),5,{TEXT("70 deg"),TEXT("80 deg"),TEXT("87 deg"),TEXT("95 deg"),TEXT("105 deg")},
                TEXT("Widen the view when walking."),TEXT("Station cameras stay aligned.")},
            {TEXT("Motion blur"),3,{TEXT("Off"),TEXT("Light"),TEXT("Medium")},
                TEXT("Blur motion on foot only."),TEXT("Off keeps turns clearer.")},
            {TEXT("Depth of field"),3,{TEXT("Off"),TEXT("Near"),TEXT("Room")},
                TEXT("Focus the walking camera at"),TEXT("1.45 m or 4.25 m.")},
            {TEXT("Film grain"),3,{TEXT("Off"),TEXT("Fine"),TEXT("Strong")},
                TEXT("Add film texture on foot."),TEXT("Off keeps flat colors clean.")},
            {TEXT("Color fringe"),3,{TEXT("Off"),TEXT("Light"),TEXT("Medium")},
                TEXT("Separate colors at the edges"),TEXT("of the walking camera lens.")},
            {TEXT("Vignette"),3,{TEXT("Off"),TEXT("Soft"),TEXT("Strong")},
                TEXT("Darken the corners of the"),TEXT("walking camera image.")},
            {TEXT("Sharpening"),3,{TEXT("Off"),TEXT("Natural"),TEXT("Crisp")},
                TEXT("Increase edge contrast in 3D."),TEXT("Use Natural to reduce halos.")},
            {TEXT("Visual progress"),2,{TEXT("Full fidelity"),TEXT("Evolution")},
                TEXT("Evolution reveals upgrades"),TEXT("with progress. Same game rules.")},
            {TEXT("DLSS / DLAA"),6,{TEXT("Engine"),TEXT("DLAA"),TEXT("Quality"),TEXT("Balanced"),TEXT("Performance"),TEXT("Ultra Perf.")},
             TEXT("DLAA uses native resolution."),TEXT("DLSS renders fewer pixels.")},
            {TEXT("NVIDIA Reflex"),3,{TEXT("Off"),TEXT("On"),TEXT("On + Boost")},
             TEXT("On reduces queued work."),TEXT("Boost may draw more power.")},
            {TEXT("Frame generation"),6,{TEXT("Off"),TEXT("2x"),TEXT("3x"),TEXT("4x"),TEXT("5x"),TEXT("6x")},
             TEXT("Adds interpolated frames."),TEXT("Session only. Requires Reflex.")},
            {TEXT("Ray reconstruction"),1,{TEXT("Off")},TEXT("Ray tracing is required."),TEXT("Denoising qualification pending.")},
            {TEXT("DLSS input"),1,{TEXT("")},TEXT("Input is an estimate."),TEXT("NGX may round dimensions.")},
            {TEXT("Presented"),1,{TEXT("")},TEXT("Reported by Streamline."),TEXT("Game FPS excludes generated frames.")},
            {TEXT("Game to render"),1,{TEXT("")},TEXT("Reflex software timing."),TEXT("Excludes display and mouse.")},
            {TEXT("Graphics path"),1,{TEXT("")},TEXT("Internal graphics test."),TEXT("Engine keeps native and TSR.")}
        };
        constexpr int32 Rows=8;
        static constexpr const TCHAR* Tabs[]={TEXT("1  Rendering"),TEXT("2  Detail"),TEXT("3  Camera & world"),TEXT("4  NVIDIA")};
        static_assert(UE_ARRAY_COUNT(Lines)==Rows*UE_ARRAY_COUNT(Tabs));
        const auto SelectedColumn=[&](int32 Index)
        {
            const int32 Values[]={Graphics.Preset,Graphics.ScaleIndex,Graphics.FrameLimit,Graphics.Shadows,
                Graphics.Reflections,Graphics.GI,int32(Graphics.bShowFPS),Graphics.ReflexMode,
                Graphics.Output,Graphics.VSync,Graphics.Temporal,Graphics.Textures,Graphics.Filtering,
                Graphics.Foliage,Graphics.Atmosphere,Graphics.Effects,Graphics.Lens,Graphics.Motion,
                Graphics.Focus,Graphics.Grain,Graphics.Fringe,Graphics.Vignette,Graphics.Sharpen,int32(Graphics.bEvolution),
                Graphics.NV.Effective,Graphics.ReflexMode,Graphics.NV.AppliedGeneration,0,0,0,0,0};
            static_assert(UE_ARRAY_COUNT(Values)==UE_ARRAY_COUNT(Lines));
            return FRealismGraphics::ValueToChoice(Index,Values[Index]);
        };
        const auto CountFor=[&](int32 Index){return Index==8 ? Graphics.OutputChoices : Lines[Index].Count;};
        const auto Locked=[&](int32 Index)
        {
            return (Index==24 && !Graphics.NV.Any()) || Index>=27 ||
                   (Index==26 && !Graphics.NV.bFG[1] && !Graphics.NV.bFG[2] && !Graphics.NV.bFG[3] && !Graphics.NV.bFG[4] && !Graphics.NV.bFG[5]) ||
                   ((Index==1 || Index==10) && Graphics.NV.Effective) ||
                   ((Index==7 || Index==25) && !Graphics.bReflexAvailable) || (Index==8 && Graphics.OutputChoices<2) ||
                   (Index==9 && Graphics.bSyncLocked);
        };
        const auto Allowed=[&](int32 Index,int32 Column)
        {
            if(Index==24) return Graphics.NV.Allows(Column);
            if(Index==26) return Graphics.NV.CanGenerate(Column);
            return true;
        };
        const auto ChoiceEdge=[&](int32 Index,int32 Edge)
        {
            static constexpr float Edges[]={458,594,722,818,938,1105,1326};
            if(Index==0 || Index==4 || Index==5) return Edges[Edge];
            const float Width=Index%Rows==0 ? 868.f : 480.f;
            return 458.f+Width*Edge/FMath::Max(1,CountFor(Index));
        };
        static constexpr float Midpoints[]={260,321,382,443,504,565,621,669};
        const auto ChoiceHot=[&](int32 Index,int32 Column)
        {
            const float X=ChoiceEdge(Index,Column),Half=Index%Rows>=6 ? 18.f : 22.f;
            return Over(X,Midpoints[Index%Rows]-Half,ChoiceEdge(Index,Column+1)-X,Half*2);
        };
        const FKey TabKeys[]={EKeys::One,EKeys::Two,EKeys::Three,EKeys::Four};
        for(int32 I=0;I<4;++I)
            if(Pressed(TabKeys[I]) || (Click && Over(261+I*192.f,713,184,52)))
                GraphicsRow=I*Rows;
        const int32 Page=GraphicsRow/Rows, First=Page*Rows;
        const int32 RowStep=int32(Pressed(EKeys::Down))-int32(Pressed(EKeys::Up));
        GraphicsRow=First+(GraphicsRow+Rows+RowStep)%Rows;
        const int32 Direction=int32(Pressed(EKeys::Right))-int32(Pressed(EKeys::Left));
        const FVector2D MenuPointer(MX,MY);
        if(Mouse && !Click && (RowStep || Direction)) GraphicsKeyPointer=MenuPointer;
        else if(!Mouse || Click || !GraphicsKeyPointer.Equals(MenuPointer,1.)) GraphicsKeyPointer=FVector2D(-1.,-1.);
        const bool PreviewHover=GraphicsKeyPointer.X<0.;
        int32 RequestedColumn=INDEX_NONE;
        if(Direction && !Locked(GraphicsRow))
        {
            const int32 Count=CountFor(GraphicsRow),Column=SelectedColumn(GraphicsRow);
            RequestedColumn=Column==INDEX_NONE ? (Direction>0 ? 0 : Count-1) : (Column+Direction+Count)%Count;
        }
        if(RequestedColumn!=INDEX_NONE)
        {
            for(int32 Step=0;Step<CountFor(GraphicsRow) && !Allowed(GraphicsRow,RequestedColumn);++Step)
                RequestedColumn=(RequestedColumn+Direction+CountFor(GraphicsRow))%CountFor(GraphicsRow);
        }
        if(Click)
            for(int32 I=First;I<First+Rows;++I)
                for(int32 Column=0;Column<CountFor(I);++Column)
                    if(ChoiceHot(I,Column) && Allowed(I,Column)) { GraphicsRow=I; RequestedColumn=Column; }
        if(RequestedColumn!=INDEX_NONE && !Locked(GraphicsRow) && RequestedColumn!=SelectedColumn(GraphicsRow))
        {
            const int32 Requested=FRealismGraphics::ChoiceToValue(GraphicsRow,RequestedColumn);
            if((GraphicsRow>=3 && GraphicsRow<=5) || (GraphicsRow>=11 && GraphicsRow<=15))
                Graphics.BeginCustom();
            switch(GraphicsRow)
            {
            case 0: Graphics.SelectPreset(Requested); break;
            case 1: Graphics.ScaleIndex=Requested; break;
            case 2: Graphics.FrameLimit=Requested; break;
            case 3: Graphics.Shadows=Requested; break;
            case 4:
                Graphics.Reflections=Requested;
                if(Requested>=2 && Graphics.GI<2) Graphics.GI=Requested;
                break;
            case 5:
                Graphics.GI=Requested;
                if(Requested<2 && Graphics.Reflections>=2) Graphics.Reflections=1;
                break;
            case 6: Graphics.bShowFPS=Requested!=0; break;
            case 7: case 25: Graphics.ReflexMode=Requested; if(!Requested) Graphics.NV.Generation=0; break;
            case 24: Graphics.NV.Requested=Requested; break;
            case 26: Graphics.NV.Generation=Requested; break;
            case 8: Graphics.ChangeOutput(Requested); break;
            case 9: Graphics.VSync=Requested; if(Requested) Graphics.NV.Generation=0; break;
            case 10: Graphics.Temporal=Requested; break;
            case 11: Graphics.Textures=Requested; break;
            case 12: Graphics.Filtering=Requested; break;
            case 13: Graphics.Foliage=Requested; break;
            case 14: Graphics.Atmosphere=Requested; break;
            case 15: Graphics.Effects=Requested; break;
            case 16: Graphics.Lens=Requested; break;
            case 17: Graphics.Motion=Requested; break;
            case 18: Graphics.Focus=Requested; break;
            case 19: Graphics.Grain=Requested; break;
            case 20: Graphics.Fringe=Requested; break;
            case 21: Graphics.Vignette=Requested; break;
            case 22: Graphics.Sharpen=Requested; break;
            case 23: Graphics.bEvolution=Requested!=0; break;
            }
            ApplyGraphics();
        }

        const auto Actual=[](const TCHAR* Key,int32 Fallback)
        {
            const auto* Setting=IConsoleManager::Get().FindConsoleVariable(Key);
            return Setting ? FMath::RoundToInt(Setting->GetFloat()) : Fallback;
        };
        const int32 ActiveAA=Actual(TEXT("r.AntiAliasingMethod"),Graphics.AAMethod());
        const int32 ActiveSync=Actual(TEXT("r.VSync"),Graphics.VSync);
        int32 HelpRow=GraphicsRow,HoverColumn=INDEX_NONE;
        for(int32 Index=First;Index<First+Rows;++Index)
        {
            const int32 Row=Index-First;
            const auto& Line=Lines[Index];
            const float Y=Midpoints[Row],Half=Row>=6 ? 18.f : 22.f;
            const float W=Row==0 ? 868.f : 480.f;
            const bool HotLine=PreviewHover && Over(257,Y-Half,201+W,2*Half);
            if(HotLine) HelpRow=Index;
            if(Index==GraphicsRow) Box(257,Y-13,4,26,StudioLime);
            if(Index==0 && Graphics.Preset==FRealismGraphics::Custom)
            {
                ShellUI.Body(Line.Label,274,Y-11,20,StudioWhite);
                ShellUI.Type(TEXT("CUSTOM"),274,Y+12,17,StudioLime,700);
            }
            else ShellUI.Body(Line.Label,274,Y,21,HotLine ? StudioLime : StudioWhite,0,174);
            Round(458,Y-Half,W,2*Half,6,Graphite);
            if(Locked(Index))
            {
                const float Latency=Index==30 ? Graphics.ReflexLatencyMs() : 0.f;
                FString Message;
                if(Index==24) Message=Graphics.NV.Reason;
                if(Index==26) Message=Graphics.NV.FrameReason;
                if(Index==27) Message=Graphics.NV.bRRCapable ? TEXT("Validation pending") : TEXT("Hardware RT required");
                if(Index==28) Message=Graphics.NV.Effective ? FString::Printf(TEXT("%.2f%% of output"),Graphics.InputScale()) : TEXT("Engine controlled");
                if(Index==29) Message=Graphics.NV.PresentStatus();
                if(Index==30) Message=Latency>0.f ? FString::Printf(TEXT("%.2f ms"),Latency) : TEXT("No timing data");
                if(Index==31) Message=Graphics.NV.Any() ? TEXT("Internal NVIDIA preview") : TEXT("Native / TSR fallback");
                const TCHAR* Reason=!Message.IsEmpty() ? *Message :
                    Index==1 || Index==10 ? TEXT("Managed by NVIDIA (tab 4)") :
                    Index==7 || Index==25 ? TEXT("Reflex unavailable") :
                    Index==8 ? (Graphics.OutputChoices ? TEXT("Borderless desktop") : TEXT("Output set by launcher")) :
                    ActiveSync ? TEXT("On by system override") : TEXT("Off by system override");
                ShellUI.Body(Reason,458+W*.5f,Y,19,MutedUI,.5f);
                continue;
            }
            const int32 Active=SelectedColumn(Index);
            for(int32 Column=0;Column<CountFor(Index);++Column)
            {
                const float X=ChoiceEdge(Index,Column),Pitch=ChoiceEdge(Index,Column+1)-X;
                const bool Available=Allowed(Index,Column);
                const bool Chosen=Active==Column,Hot=HotLine && ChoiceHot(Index,Column);
                if(Hot) HoverColumn=Column;
                if(Chosen || (Hot && Available)) Round(X+2,Y-Half+2,Pitch-4,2*Half-4,5,Chosen ? Lit : Raised);
                if(Chosen) Box(X+Pitch*.5f-12,Y+Half-5,24,2,StudioLime);
                ShellUI.Type(Line.Choices[Column],X+Pitch*.5f,Y-1,Index==24?17:19,!Available ? MutedUI.CopyWithNewOpacity(.40f) : Chosen ? StudioLime : Hot ? StudioWhite : MutedUI,
                             Chosen ? 700 : 500,.5f,Pitch-12);
            }
        }

        // The viewport and live CVars are authoritative. The internal texture
        // extent can be rounded by the renderer independently of UI scale.
        const int32 Primary=Actual(TEXT("r.ScreenPercentage"),Graphics.Percent());
        const int32 Secondary=Actual(TEXT("r.SecondaryScreenPercentage.GameViewport"),100);
        const bool Known=Primary>0 && Secondary>0 && Actual(TEXT("r.DynamicRes.OperationMode"),0)==0;
        const int32 Percent=FMath::RoundToInt(float(Primary)*float(Secondary)*.01f);
        const bool Override=!Known || Primary!=FMath::RoundToInt(Graphics.InputScale()) ||
            (Graphics.NV.Effective && Actual(TEXT("r.NGX.DLSS.Enable"),0)!=1) || Secondary!=100 || ActiveAA!=Graphics.AAMethod();
        const auto PixelSize=[&](int32 Amount)
        {
            return FString::Printf(TEXT("%d x %d"),FMath::RoundToInt(Canvas->SizeX*Amount*.01f),
                                   FMath::RoundToInt(Canvas->SizeY*Amount*.01f));
        };
        const int32 Limit=Actual(TEXT("t.MaxFPS"),Graphics.Cap());
        const TCHAR* AAName=Graphics.NV.Effective==1 ? TEXT("DLAA") : Graphics.NV.Effective>1 ? TEXT("DLSS") : ActiveAA==4 ? TEXT("TSR") : ActiveAA==2 ? TEXT("TAA") : TEXT("Other");
        ShellUI.Field(964,300,362,382,Hairline,Graphite,false);
        ShellUI.Type(TEXT("OUTPUT"),987,329,17,MutedUI,600);
        ShellUI.Type(Override ? FString(TEXT("OVERRIDE")) :
            FString::Printf(TEXT("%s  /  %s"),Percent==100 ? TEXT("Native") : TEXT("Upscaled"),AAName),
            1303,329,17,Override ? WarnAmber : StudioLime,600,1,207);
        ShellUI.Type(PixelSize(100),987,368,34,StudioWhite,700,0,318);
        const auto Metric=[&](float Y,const TCHAR* Label,const FString& Value,bool Warn=false)
        {
            ShellUI.Body(Label,987,Y,18,MutedUI,0,137);
            ShellUI.Type(Value,1303,Y,18,Warn ? WarnAmber : StudioWhite,600,1,176);
        };
        Metric(411,TEXT("Estimated 3D"),Known ? (Graphics.NV.Effective && !Override ?
            FString::Printf(TEXT("%d x %d"),FMath::RoundToInt(Canvas->SizeX*Graphics.InputScale()*.01f),
                FMath::RoundToInt(Canvas->SizeY*Graphics.InputScale()*.01f)) : PixelSize(Percent)) : FString(TEXT("Variable")),Override);
        Metric(444,TEXT("Frame limit"),Limit ? FString::Printf(TEXT("%d FPS"),Limit) : FString(TEXT("Unlimited")),Limit!=Graphics.Cap());
        Metric(477,Limit>0 ? TEXT("At the limit") : TEXT("At 100 FPS"),
               FString::Printf(TEXT("%.2f ms"),1000./(Limit>0 ? Limit : 100)));
        Metric(510,TEXT("VSync"),ActiveSync ? TEXT("On") : TEXT("Off"));
        Box(987,535,316,1,Hairline);
        const auto& FocusLine=Lines[HelpRow];
        const int32 HelpColumn=HoverColumn!=INDEX_NONE ? HoverColumn : SelectedColumn(HelpRow);
        const TCHAR* HelpTitle=FocusLine.Label;
        const TCHAR* Tip=FocusLine.Tip;
        const TCHAR* Detail=FocusLine.Detail;
        if(HelpRow==0 && HelpColumn>=0)
        {
            static constexpr const TCHAR* PresetTips[][2]={
                {TEXT("Low shadows and lighter foliage."),TEXT("No reflections or indirect light.")},
                {TEXT("Medium shadows, ambient light"),TEXT("and screen-space reflections.")},
                {TEXT("Medium shadows and efficient"),TEXT("Lumen lighting and reflections.")},
                {TEXT("High shadows and full Lumen"),TEXT("lighting and reflections.")},
                {TEXT("Quality lighting and a finer sky."),TEXT("TSR history uses 125% resolution.")},
                {TEXT("Highest atmospheric sampling."),TEXT("150% TSR history uses more VRAM.")}
            };
            HelpTitle=FocusLine.Choices[HelpColumn];
            Tip=PresetTips[HelpColumn][0];
            Detail=PresetTips[HelpColumn][1];
        }
        else if(HelpRow==4 && HelpColumn>=2)
        {
            Tip=TEXT("Enables Lumen indirect light.");
            Detail=TEXT("Lumen+ traces more detail.");
        }
        else if(HelpRow==5 && HelpColumn<2 && Graphics.Reflections>=2)
        {
            Tip=TEXT("Turning off Lumen lighting");
            Detail=TEXT("switches reflections to screen space.");
        }
        else if(HelpRow==7 && Locked(7))
        {
            Tip=TEXT("No supported Reflex provider.");
            Detail=TEXT("Normal frame pacing is active.");
        }
        else if(HelpRow==8 && Graphics.OutputChoices==0)
        {
            Tip=TEXT("This launch fixes the viewport.");
            Detail=TEXT("Render scale remains adjustable.");
        }
        else if(HelpRow==24 && HelpColumn>0)
        {
            HelpTitle=FocusLine.Choices[HelpColumn];
            Tip=Graphics.NV.Allows(HelpColumn) ? (HelpColumn==1 ? TEXT("DLAA at full resolution.") : TEXT("DLSS Super Resolution.")) : *Graphics.NV.Reason;
            Detail=TEXT("Engine restores the prior scale.");
        }
        else if(HelpRow==24 && Locked(24)) {Tip=*Graphics.NV.Reason;Detail=TEXT("Use TAA or TSR in Detail.");}
        else if(HelpRow==1 || HelpRow==10)
        {
            if(Graphics.NV.Effective){Tip=TEXT("NVIDIA manages this setting.");Detail=TEXT("Select Engine on tab 4 to edit.");}
            else if(HelpRow==10){Tip=TEXT("Engine anti-aliasing.");Detail=TEXT("DLAA and DLSS are on tab 4.");}
        }
        else if(HelpRow==23 && HelpColumn==0)
        {
            Tip=TEXT("All visual upgrades are visible");
            Detail=TEXT("from day one at your settings.");
        }
        ShellUI.Type(HelpTitle,987,569,21,StudioLime,600,0,316);
        ShellUI.Body(Tip,987,609,19,StudioWhite,0,316);
        ShellUI.Body(Detail,987,636,19,StudioWhite,0,316);
        for(int32 I=0;I<4;++I)
        {
            const float X=261+192.f*I;
            const bool Hot=Over(X,713,184,52);
            if(Page==I || Hot) Round(X,713,184,52,6,Page==I ? Lit : Raised);
            ShellUI.Type(Tabs[I],X+92,739,18,Page==I ? StudioLime : Hot ? StudioWhite : MutedUI,600,.5f,170);
        }
        const bool ResetHot=Over(1053,713,184,52);
        Round(1053,713,184,52,6,ResetHot ? Raised : Graphite);
        ShellUI.Type(TEXT("Reset defaults"),1145,739,18,ResetHot ? StudioLime : StudioWhite,600,.5f,168);
        if (Click && ResetHot)
        {
            Graphics.NV.Requested=Graphics.NV.Generation=0;
            Graphics.SelectPreset(1);
            Graphics.ScaleIndex=3; Graphics.FrameLimit=3;
            Graphics.VSync=0; Graphics.Temporal=0;
            Graphics.Lens=2; Graphics.Motion=0; Graphics.Focus=0;
            Graphics.Grain=0; Graphics.Fringe=0; Graphics.Vignette=1; Graphics.Sharpen=1;
            Graphics.bShowFPS=false; Graphics.bEvolution=false; Graphics.ReflexMode=0;
            ApplyGraphics();
            Cue(Vectra::UiConfirm);
        }
        return;
    }

    if (bSettingsKeys)
    {
        bMusicDrag=bSpeedDrag=false;
#include "SettingsKeys.inl"
    }

    // Handle the original press and subsequent movement separately so dragging
    // from an unrelated control across the slider cannot change sensitivity.
    constexpr float TrackX=410.f, TrackW=448.f, TrackY=352.f;
    const bool TrackHot=Over(397,330,474,44);
    const bool SlowHot=Over(340,330,44,44);
    const bool FastHot=Over(884,330,44,44);
    bool Held=Down54(EKeys::LeftMouseButton);
#if !UE_BUILD_SHIPPING
    if (bTestPointer) Held=bTestHeld;
#endif
    if (Click) bSpeedDrag=TrackHot;
    if (bSpeedDrag && Mouse && (Held || Click || PlayerOwner->WasInputKeyJustReleased(EKeys::LeftMouseButton)))
    {
        const float Fraction=FMath::Clamp((MX-TrackX)/TrackW,0.f,1.f);
        LookSpeed=(4+FMath::RoundToInt(16.f*Fraction))/10.f;
    }
    if (!Held || !Mouse) bSpeedDrag=false;
    const int32 Step=int32(Pressed(EKeys::Right) || (Click && FastHot)) -
                     int32(Pressed(EKeys::Left) || (Click && SlowHot));
    if (Step && !bSpeedDrag) LookSpeed=FMath::Clamp(FMath::RoundToInt(LookSpeed*10.f)+Step,4,20)/10.f;

    // Mouse, speaker and camera illustrations share an anti-aliased 2.2px stroke.
    const auto IconBed = [&](float Y)
    {
        Round(269,Y-28,56,56,12,IconGround);
    };
    const auto DrawArc = [&](VectraUI::FCanvasFill& Fill,float CX,float CY,float R,float A0,float A1,int32 Segs,float W,FLinearColor C)
    {
        for (int32 K=0; K<Segs; ++K)
        {
            const float T0=FMath::Lerp(A0,A1,float(K)/Segs);
            const float T1=FMath::Lerp(A0,A1,float(K+1)/Segs);
            Fill.Segment(Left+(CX+R*FMath::Cos(T0))*Scale,Top+(CY+R*FMath::Sin(T0))*Scale,
                         Left+(CX+R*FMath::Cos(T1))*Scale,Top+(CY+R*FMath::Sin(T1))*Scale,
                         W*Scale,C,0.7f*Scale);
        }
    };
    const auto DrawSeg = [&](VectraUI::FCanvasFill& Fill,float X0,float Y0,float X1,float Y1,float W,FLinearColor C)
    {
        Fill.Segment(Left+X0*Scale,Top+Y0*Scale,Left+X1*Scale,Top+Y1*Scale,W*Scale,C,0.7f*Scale);
    };
    IconBed(278);
    {
        // Uniform anti-aliased mouse outline (outer rounded capsule + clean split + scroll pill).
        VectraUI::FCanvasFill MouseIcon(256);
        const float W=2.2f;
        // Left & right vertical walls, top & bottom semicircles centered at (297,272) and (297,284), R=11.
        DrawSeg(MouseIcon,286,272,286,284,W,StudioLime);
        DrawSeg(MouseIcon,308,272,308,284,W,StudioLime);
        DrawArc(MouseIcon,297,272,11.f,UE_PI,UE_TWO_PI,12,W,StudioLime);
        DrawArc(MouseIcon,297,284,11.f,0.f,UE_PI,12,W,StudioLime);
        // Clean horizontal divider and vertical button split.
        DrawSeg(MouseIcon,286,275,308,275,W,StudioLime);
        DrawSeg(MouseIcon,297,261,297,266,W,StudioLime);
        DrawSeg(MouseIcon,297,272,297,275,W,StudioLime);
        // Rounded scroll wheel pill.
        MouseIcon.SoftRect(Left+294.75f*Scale,Top+265.5f*Scale,4.5f*Scale,7.5f*Scale,2.25f*Scale,StudioLime,.55f*Scale,.55f*Scale);
        MouseIcon.Flush(Canvas);
    }
    Text(TEXT("Mouse speed"),346,248,28,SettingsText,0,true);
    Text(TEXT("Drag the slider or use the left and right arrow keys."),346,286,21,MutedUI,0,false,568);
    Round(829,245,97,39,6,Lit);
    Text(FString::Printf(TEXT("%.1fx"),LookSpeed),877,252,24,StudioLime,.5f,true);
    const auto StepButton = [&](float X,bool Increase,bool Hot,bool Enabled)
    {
        Round(X,330,44,44,7,Hot && Enabled ? Lit : Raised);
        const FLinearColor Mark=Enabled ? (Hot ? StudioLime : SettingsText) : MutedUI;
        Box(X+14,351,16,2,Mark);
        if (Increase) Box(X+21,344,2,16,Mark);
    };
    StepButton(340,false,SlowHot,LookSpeed>.4f);
    StepButton(884,true,FastHot,LookSpeed<2.f);
    const float Pos=FMath::Clamp((LookSpeed-.4f)/1.6f,0.f,1.f);
    const float Knob=TrackX+TrackW*Pos;
    Round(TrackX,TrackY-3,TrackW,6,3,Rail);
    if (Pos>0.f) Round(TrackX,TrackY-3,TrackW*Pos,6,3,StudioLime);
    for (int32 I=0; I<=16; ++I)
    {
        const float X=TrackX+TrackW*I/16.f;
        const bool Major=I==0 || I==6 || I==16;
        Box(X-1,365,2,Major ? 8 : 4,X<=Knob ? StudioLime : Rail);
    }
    if (TrackHot || bSpeedDrag) Round(Knob-17,TrackY-17,34,34,17,StudioLime.CopyWithNewOpacity(.17f));
    Round(Knob-11,TrackY-11,22,22,11,SettingsText);
    Round(Knob-6,TrackY-6,12,12,6,Lit);
    Text(TEXT("0.4x"),TrackX,381,17,MutedUI,.5f);
    Text(TEXT("1.0x"),TrackX+168,381,17,MutedUI,.5f);
    Text(TEXT("2.0x"),TrackX+TrackW,381,17,MutedUI,.5f);
    Box(273,424,655,1,Hairline);
    Box(273,545,655,1,Hairline);

    const auto ToggleRow = [&](float Y,const TCHAR* Name,const TCHAR* Hint,const TCHAR* Key,const FKey& Code,bool Enabled)
    {
        const bool Hot=Over(253,Y-53,691,106);
        const bool On=Enabled != (Pressed(Code) || (Hot && Click));
        if (Hot) Round(253,Y-53,691,106,9,Raised);
        IconBed(Y);
        Text(Name,346,Y-31,26,SettingsText,0,true,375);
        Text(Hint,346,Y+7,20,MutedUI,0,false,435);
        Keycap(756,Y-15,34,Key,Hot);
        Text(On ? TEXT("On") : TEXT("Off"),849,Y-11,22,On ? StudioLime : MutedUI,1,true);
        Round(866,Y-16,62,32,16,On ? StudioLime : Rail);
        Round(On ? 900 : 870,Y-12,24,24,12,On ? SurfaceUI : SettingsText);
        return On;
    };
    const bool PrevMutedPref=bMuted;
    bMuted=!ToggleRow(485,TEXT("Game sound"),TEXT("All sound, including the radio."),TEXT("M"),EKeys::M,!bMuted);
    if (bMuted!=PrevMutedPref) SavePreferences();
    bReducedMotion=ToggleRow(608,TEXT("Reduce camera motion"),TEXT("Skip camera moves and part animations."),TEXT("R"),EKeys::R,bReducedMotion);

    // Speaker cone, sound waves / mute cross, and camera body share uniform rounded anti-aliased strokes.
    {
        VectraUI::FCanvasFill IconFill(384);
        const float W=2.2f;
        // Speaker: crisp closed polygon outline.
        DrawSeg(IconFill,281,479.5f,281,490.5f,W,StudioLime);
        DrawSeg(IconFill,281,479.5f,288,479.5f,W,StudioLime);
        DrawSeg(IconFill,281,490.5f,288,490.5f,W,StudioLime);
        DrawSeg(IconFill,288,479.5f,296.5f,472,W,StudioLime);
        DrawSeg(IconFill,288,490.5f,296.5f,498,W,StudioLime);
        DrawSeg(IconFill,296.5f,472,296.5f,498,W,StudioLime);
        if (bMuted)
        {
            DrawSeg(IconFill,303.5f,480.5f,312.5f,489.5f,W,StudioLime);
            DrawSeg(IconFill,303.5f,489.5f,312.5f,480.5f,W,StudioLime);
        }
        else
        {
            DrawArc(IconFill,299.5f,485,7.f,-0.82f,0.82f,10,W,StudioLime);
            DrawArc(IconFill,299.5f,485,12.5f,-0.82f,0.82f,12,W,StudioLime);
        }

        // Camera: rounded rectangle outline + smoothly joined lens trapezoid + motion trails.
        const float CX0=286.f, CY0=598.5f, CX1=306.5f, CY1=617.5f, CR=3.5f;
        DrawSeg(IconFill,CX0+CR,CY0,CX1-CR,CY0,W,StudioLime);
        DrawSeg(IconFill,CX0+CR,CY1,CX1-CR,CY1,W,StudioLime);
        DrawSeg(IconFill,CX0,CY0+CR,CX0,CY1-CR,W,StudioLime);
        DrawSeg(IconFill,CX1,CY0+CR,CX1,CY1-CR,W,StudioLime);
        DrawArc(IconFill,CX0+CR,CY0+CR,CR,UE_PI,UE_PI*1.5f,5,W,StudioLime);
        DrawArc(IconFill,CX1-CR,CY0+CR,CR,-UE_HALF_PI,0.f,5,W,StudioLime);
        DrawArc(IconFill,CX1-CR,CY1-CR,CR,0.f,UE_HALF_PI,5,W,StudioLime);
        DrawArc(IconFill,CX0+CR,CY1-CR,CR,UE_HALF_PI,UE_PI,5,W,StudioLime);
        DrawSeg(IconFill,306.5f,605.f,314.5f,600.5f,W,StudioLime);
        DrawSeg(IconFill,306.5f,611.f,314.5f,615.5f,W,StudioLime);
        DrawSeg(IconFill,314.5f,600.5f,314.5f,615.5f,W,StudioLime);
        if (!bReducedMotion)
        {
            DrawSeg(IconFill,278.5f,602.5f,282.f,602.5f,W,StudioLime);
            DrawSeg(IconFill,275.5f,608.f,282.f,608.f,W,StudioLime);
            DrawSeg(IconFill,278.5f,613.5f,282.f,613.5f,W,StudioLime);
        }
        IconFill.Flush(Canvas);
    }

    // The radio and this mixer share a preset. The master switch does not
    // erase the selected channel or its volume.
    Round(964,245,362,410,11,StudioRule);
    Round(965,246,360,408,10,StudioInk);
    Round(980,247,330,1.2f,.5f,StudioWhite.CopyWithNewOpacity(.10f));
    Readout(TEXT("HOME RADIO"),993,270,18,MutedUI);
    Keycap(1261,266,35,TEXT("T"));
    const bool ChannelHot=Over(987,308,316,57);
    if (Pressed(EKeys::T) || (Click && ChannelHot)) TuneRadio(RadioStation+1);
    Round(987,308,316,57,6,ChannelHot ? Lit : SurfaceUI);
    Text(Vectra::RadioStationName(RadioStation),1003,323,26,RadioStation ? StudioLime : MutedUI,0,true,247);
    StrokeUI(1273,330,1280,337,SettingsText);
    StrokeUI(1280,337,1273,344,SettingsText);
    const bool LevelHot=Over(987,437,316,45);
    if (Click) bMusicDrag=LevelHot;
    const int32 PrevMusicLevel=MusicLevel;
    if (bMusicDrag && Mouse && (Held || Click || PlayerOwner->WasInputKeyJustReleased(EKeys::LeftMouseButton)))
        MusicLevel=FMath::Clamp(FMath::RoundToInt((MX-1000.f)/29.f),0,10);
    if (!Held || !Mouse) bMusicDrag=false;
    if (Pressed(EKeys::Up)) MusicLevel=FMath::Min(10,MusicLevel+1);
    if (Pressed(EKeys::Down)) MusicLevel=FMath::Max(0,MusicLevel-1);
    if (MusicLevel!=PrevMusicLevel) SavePreferences();
    const bool Silent=bMuted || !RadioStation || !MusicLevel || (!bTitle && !RadioVolume);
    Text(TEXT("Music volume"),993,395,22,SettingsText,0,true);
    Readout(FString::Printf(TEXT("%d%%"),MusicLevel*10),1296,397,20,Silent ? MutedUI : StudioLime,1);
    const float RadioKnob=1000.f+29.f*MusicLevel;
    Round(1000,456,290,6,3,Rail);
    if (MusicLevel>0) Round(1000,456,29.f*MusicLevel,6,3,Silent ? MutedUI : StudioLime);
    Round(RadioKnob-10,449,20,20,10,LevelHot || bMusicDrag ? StudioLime : White);
    Text(bMuted ? TEXT("Game sound is off") : TEXT("Up / Down    Adjust volume"),1145,478,18,MutedUI,.5f);
    if (!RadioVolume)
        Text(TEXT("Knob at 0%   /   Use +/- at the radio"),1145,507,18,WarnAmber,.5f,true,310);
    else
        Text(FString::Printf(TEXT("Home radio knob    %d%%"),RadioVolume*10),1145,507,18,MutedUI,.5f);
    Box(990,539,310,1,Hairline);
    Text(TEXT("Output resolution"),1145,559,20,MutedUI,.5f);
    Text(FString::Printf(TEXT("%d x %d"),Canvas->SizeX,Canvas->SizeY),1145,592,30,SettingsText,.5f,true,305);

    // The title has no active company to save or leave. Its own exit
    // confirmation remains available after returning to the slot picker.
    if (bTitle)
    {
        Text(TEXT("Settings apply to all three save slots."),269,728,21,MutedUI);
        return;
    }
    const bool QuitHot=Over(269,713,178,52);
    const bool TitleHot=Over(463,713,202,52);
    Round(268,712,180,54,8,QuitHot ? FLinearColor(.55f,.18f,.12f) : StudioRule);
    Round(269,713,178,52,7,QuitHot ? FLinearColor(.24f,.07f,.045f) : StudioInk);
    Text(TEXT("Exit Game"),358,727,23,QuitHot?White:SettingsText,.5f,true);
    Round(462,712,204,54,8,TitleHot ? Swatch(0x45585B) : StudioRule);
    Round(463,713,202,52,7,TitleHot ? Swatch(0x2B383B) : StudioInk);
    Text(TEXT("Main Menu"),564,727,23,SettingsText,.5f,true);
    if (Click && (QuitHot || TitleHot)) Ask(QuitHot ? EPrompt::Exit : EPrompt::Menu);
    if (bSaveFailed)
        Text(TEXT("Save failed. Check disk space and try again."),895,728,21,FLinearColor(1.f,.52f,.25f),.5f,true,403);
    else if (ActiveSlot>=0)
        Text(FString::Printf(TEXT("Progress saved in slot %02d"),ActiveSlot+1),895,728,21,MutedUI,.5f);
    else Text(TEXT("Game paused"),895,728,21,MutedUI,.5f,false,403);
    return;
}
