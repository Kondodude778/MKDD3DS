    static void beginLogicTick(){
        if(GetGameAudioMain()->isActive())GetGameAudioMain()->frameWork();
        NetGameMgr::mspNetGameMgr->adjustFrame();
        Clock::move();
        PadMgr::framework();
        NetGameMgr::mspNetGameMgr->framework();
    }
    void beginFrame(){
        CardMgr::probe();
        checkDVDState();
        ddMusicPause(PauseManager::tstPause());
        ddMusicPump();
        mspDisplay->beginRender();
        j3dSys.drawInit();
    }
    void run(){
        while(ddAppLoop()){
            beginFrame();
            unsigned scene=AppMgr::clockScene();
            bool paused=PauseManager::tstPause();
            unsigned due=ddStepsDue(scene);
            ddDisplayTicks=due;
            if(due)beginLogicTick();
            AppMgr::draw();
            endRender();
            for(unsigned step=0;step<due;++step){
                if(step)beginLogicTick();
                ddIntermediateStep=step+1<due;
                AppMgr::calc();
                if(AppMgr::clockScene()!=scene||PauseManager::tstPause()!=paused){
                    ddResetClock();
                    break;
                }
            }
            ddIntermediateStep=false;
            endFrame();
        }
    }
