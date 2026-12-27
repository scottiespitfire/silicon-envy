        // Part of FHomeScene. Only Tune, Answer and Advance repaint this set.
        USceneComponent *QuizLayer=nullptr,*QuizBoard=nullptr,*QuizFinal=nullptr,*QuizCat=nullptr;
        CherryQuiz::FGame Quiz;
        int32 QuizBest=0;
        UTextRenderComponent *QuizTopic=nullptr,*QuizPoints=nullptr,*QuizFooter=nullptr;
        UTextRenderComponent *QuizLines[2]{},*QuizAnswers[3]{},*QuizMarks[3]{};
        UTextRenderComponent *QuizResult=nullptr,*QuizTotal=nullptr,*QuizRecord=nullptr;
        FBatch *QuizRight=nullptr,*QuizPicked=nullptr,*QuizEyes[2]{};
        FRandomStream QuizVisitors{18059};
        bool QuizOnFinal=false,QuizVisitor=false;
        int32 QuizTake=INDEX_NONE;

        static constexpr double QuizRow(int32 Slot) {return .25-7.34*Slot;}

        void BuildQuiz(Interior::FBuilder& B)
        {
            using namespace Interior;
            auto Group=[&](USceneComponent* Parent)
            {
                auto* Node=NewObject<USceneComponent>(B.Owner);
                Node->SetMobility(EComponentMobility::Movable);
                Node->SetupAttachment(Parent);
                Node->RegisterComponent();
                return Node;
            };
            QuizLayer=Group(B.Owner->GetRootComponent());
            QuizLayer->SetRelativeLocationAndRotation(Television,TVAngle);
            QuizBoard=Group(QuizLayer);
            QuizFinal=Group(QuizLayer);
            QuizCat=Group(QuizFinal);
            auto Fill=[&](USceneComponent* Parent,FLinearColor Tint)
            {
                auto* Batch=B.Finish(Tint,false,Parent);
                Dye(Batch)->SetScalarParameterValue(TEXT("Emission"),.73f);
                Dye(Batch)->SetScalarParameterValue(TEXT("Detail"),0.f);
                return Batch;
            };
            auto Caption=[&](USceneComponent* Parent,double X,double Z,float Size,const TCHAR* Words=TEXT(""))
            {
                auto* Copy=B.Type({X,.31,Z},Size,Words,Parent);
                Copy->SetTextRenderColor(FColor(13,34,38));
                return Copy;
            };
            const FLinearColor Petrol(.006f,.042f,.055f), QuizIvory(.794f,.818f,.744f);
            const FLinearColor Ice(.428f,.737f,.731f), Lime(.514f,.912f,.101f);
            auto* Field=Fill(QuizLayer,Petrol);
            auto* TrimBar=Fill(QuizLayer,Ice);
            auto* Badge=Fill(QuizLayer,Lime);
            Put(Field,{0.,0.,0.},{96.,.04,54.});
            Put(Badge,{-27.5,.06,22.},{31.,.02,6.6});
            Put(TrimBar,{3.2,.06,22.},{26.5,.02,6.6});
            Put(TrimBar,{30.2,.06,22.},{23.5,.02,6.6});
            Put(TrimBar,{0.,.06,-22.15},{86.,.02,6.4});
            Put(Field,{-35.4,.11,22.},{.44,.02,4.4});
            Caption(QuizLayer,-39.5,22.,3.75f,TEXT("18"));
            Caption(QuizLayer,-23.6,22.,3.65f,TEXT("QUICK FIVE"));
            QuizTopic=Caption(QuizLayer,3.2,22.,3.55f);
            QuizPoints=Caption(QuizLayer,30.2,22.,3.55f);
            QuizFooter=Caption(QuizLayer,0.,-22.15,3.95f);

            // Stable answer positions, with a blank lane behind the reticle.
            auto* Cards=Fill(QuizBoard,QuizIvory);
            auto* Numbers=Fill(QuizBoard,Ice);
            Put(Cards,{0.,.06,10.93},{92.,.02,12.88});
            for(auto& Line:QuizLines) Line=Caption(QuizBoard,0.,10.93,5.7f);
            for(int32 I=0;I<3;++I)
            {
                const double Z=QuizRow(I);
                Put(Cards,{4.8,.06,Z},{82.4,.02,6.48});
                Put(Numbers,{-41.6,.06,Z},{8.8,.02,6.48});
                Caption(QuizBoard,-41.6,Z,5.f,*FString::FromInt(I+1));
                QuizAnswers[I]=Caption(QuizBoard,-18.,Z,4.93f);
                QuizMarks[I]=Caption(QuizBoard,27.2,Z,4.48f);
            }
            QuizRight=Fill(QuizBoard,Lime);
            QuizPicked=Fill(QuizBoard,{.966f,.548f,.233f});
            for(auto* Highlight:{QuizRight,QuizPicked})
                Put(Highlight,{4.8,.13,0.},{82.4,.02,6.48});

            Put(Fill(QuizFinal,QuizIvory),{0.,.06,-.15},{92.,.02,35.1});
            QuizResult=Caption(QuizFinal,0.,11.45,5.6f);
            QuizTotal=Caption(QuizFinal,0.,-.85,13.f);
            QuizRecord=Caption(QuizFinal,0.,-12.3,4.9f);

            // A tabby peeks over the lower third. All its stripes, whiskers
            // and ears share three batches, with one active eye pose.
            auto* Coat=Fill(QuizCat,{.949f,.384f,.102f});
            auto* Fur=Fill(QuizCat,{.272f,.078f,.032f});
            auto* Inks=Fill(QuizCat,Petrol);
            QuizEyes[0]=Fill(QuizCat,Petrol);
            QuizEyes[1]=Fill(QuizCat,Petrol);
            Put(Coat,{0.,.14,0.},{21.,.02,15.5});
            Put(Coat,{0.,.14,-7.98},{16.,.02,.82});
            for(double S:{-1.,1.})
            {
                Put(Coat,{7.*S,.11,6.3},{7.,.02,7.},{45.,0.,0.});
                Put(Fur,{7.*S,.13,6.6},{4.,.02,4.},{45.,0.,0.});
                Put(Fur,{2.7*S,.17,6.34},{1.25,.02,2.86});
                Put(Inks,{1.06*S,.22,-3.62},{2.6,.02,.62},{S*26.,0.,0.});
                Put(QuizEyes[0],{4.73*S,.2,1.03},{1.61,.02,3.17});
                for(double D:{-1.,1.})
                {
                    Put(QuizEyes[1],{4.73*S+D*.92,.2,1.03},{2.19,.02,.83},{D*23.,0.,0.});
                    Put(Inks,{10.75*S,.22,-2.28+D*1.19},{6.75,.02,.56},{D*S*9.,0.,0.});
                }
            }
            Put(Fur,{0.,.17,5.82},{1.37,.02,3.88});
            Put(Inks,{0.,.19,-1.96},{1.93,.02,1.93},{45.,0.,0.});
        }

        void ShowQuiz()
        {
            // Measure the actual projected font in local units. Reserve the
            // same margins on both mounts, including at oblique sofa angles.
            auto Label=[](UTextRenderComponent* Copy,const FString& Words,float Size,float Limit)
            {
                Copy->SetText(FText::FromString(Words));
                Copy->SetWorldSize(Size);
                const double Span=Copy->GetTextLocalSize().Y;
                if(Span>Limit) Copy->SetWorldSize(float(Size*Limit/Span));
            };
            const bool Final=Quiz.Finished();
            QuizBoard->SetVisibility(!Final,true);
            QuizFinal->SetVisibility(Final,true);
            Label(QuizPoints,FString::Printf(TEXT("Score  %d"),Quiz.Score()),4.45f,23.f);
            if(Final)
            {
                // A still from the local station's blooper reel. Rotate only
                // in the screen plane so even the sideways take lies flat.
                struct FOuttake { double X,Z,Pitch; int32 Eyes; const TCHAR* Line; };
                constexpr FOuttake Takes[]={
                    {28.,-6.68,-11.,1,TEXT("Five more minutes. I was winning.")},
                    {36.25,-2.12,90.,0,TEXT("Cut! I heard a can open.")},
                    {28.,-6.39,13.,1,TEXT("I sat on the buzzer again.")},
                    {29.,7.74,180.,0,TEXT("Who flipped the camera?")}
                };
                // Retuning never rerolls the guest or changes the question deck.
                if(!QuizOnFinal)
                {
                    QuizVisitor=QuizVisitors.RandRange(0,2)!=0;
                    if(QuizVisitor)
                    {
                        constexpr int32 TakeCount=UE_ARRAY_COUNT(Takes);
                        // Start with the in-game broadcast time, then play
                        // every cut once before returning to the first.
                        QuizTake=QuizTake==INDEX_NONE ? int32(FMath::Fmod(Now.Seconds,double(TakeCount))) :
                            (QuizTake+1)%TakeCount;
                    }
                    QuizOnFinal=true;
                }
                QuizBest=FMath::Max(QuizBest,Quiz.Score());
                QuizCat->SetVisibility(QuizVisitor,true);
                if(QuizVisitor)
                {
                    const auto& Take=Takes[QuizTake];
                    QuizCat->SetRelativeLocationAndRotation({Take.X,0.,Take.Z},FRotator(Take.Pitch,0.,0.));
                    for(int32 I=0;I<2;++I) QuizEyes[I]->SetVisibility(I==Take.Eyes);
                }
                QuizResult->SetRelativeLocation({QuizVisitor ? -16. : 0.,.31,11.45});
                for(auto* Text:{QuizTotal,QuizRecord})
                    Text->SetRelativeLocation({QuizVisitor ? -16. : 0.,.31,Text==QuizTotal ? -.85 : -12.3});
                Label(QuizTopic,TEXT("Final"),4.45f,27.f);
                Label(QuizResult,Quiz.Score()==CherryQuiz::FGame::Rounds ? TEXT("Perfect five!") :
                    Quiz.Score()>=3 ? TEXT("Well played!") : TEXT("That's a wrap!"),6.2f,QuizVisitor ? 53.f : 85.f);
                Label(QuizTotal,FString::Printf(TEXT("%d / %d"),Quiz.Score(),CherryQuiz::FGame::Rounds),13.f,53.f);
                Label(QuizRecord,FString::Printf(TEXT("Session best   %d"),QuizBest),5.1f,52.f);
                Label(QuizFooter,QuizVisitor ? Takes[QuizTake].Line : TEXT("Another round?"),4.88f,86.f);
                return;
            }
            QuizOnFinal=false;
            const auto& Item=CherryQuiz::At(Quiz.Index());
            Label(QuizTopic,FString::Printf(TEXT("%d/%d  %s"),Quiz.Round(),CherryQuiz::FGame::Rounds,WCHAR_TO_TCHAR(Item.Category)),4.24f,24.5f);
            const FString Prompt(WCHAR_TO_TCHAR(Item.Prompt));
            int32 Split=INDEX_NONE;
            if(Prompt.Len()>23)
                for(int32 J=1;J<Prompt.Len()-1;++J)
                    if(Prompt[J]==TEXT(' ') && (Split==INDEX_NONE ||
                        FMath::Abs(2*J-Prompt.Len())<FMath::Abs(2*Split-Prompt.Len()))) Split=J;
            const bool Wrap=Split!=INDEX_NONE;
            QuizLines[0]->SetRelativeLocation({0.,.31,Wrap ? 13.82 : 10.93});
            QuizLines[1]->SetRelativeLocation({0.,.31,8.04});
            Label(QuizLines[0],Wrap ? Prompt.Left(Split) : Prompt,Wrap ? 5.73f : 6.36f,87.f);
            QuizLines[1]->SetVisibility(Wrap);
            if(Wrap) Label(QuizLines[1],Prompt.Mid(Split+1),5.73f,87.f);

            const bool Reveal=Quiz.Revealed(), Hit=Quiz.Selected()==Quiz.CorrectSlot();
            QuizRight->SetVisibility(Reveal);
            QuizPicked->SetVisibility(Reveal && !Hit);
            if(Reveal)
            {
                QuizRight->SetRelativeLocation({0.,0.,QuizRow(Quiz.CorrectSlot())});
                if(!Hit) QuizPicked->SetRelativeLocation({0.,0.,QuizRow(Quiz.Selected())});
            }
            for(int32 I=0;I<3;++I)
            {
                Label(QuizAnswers[I],WCHAR_TO_TCHAR(Item.Answers[Quiz.Choice(I)]),5.24f,34.8f);
                const bool Mine=I==Quiz.Selected(), Right=I==Quiz.CorrectSlot();
                QuizMarks[I]->SetVisibility(Reveal && (Mine || Right));
                if(Reveal && (Mine || Right))
                    Label(QuizMarks[I],Mine ? (Right ? TEXT("You got it!") : TEXT("Your pick")) :
                        TEXT("Correct"),4.68f,33.f);
            }
            Label(QuizFooter,Reveal ? WCHAR_TO_TCHAR(Item.Reveal) : TEXT("Choose your answer"),4.6f,82.f);
        }
