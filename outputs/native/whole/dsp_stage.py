"""Wire up PAL THP audio when the full JAS engine is not running yet."""
def adapt(path,s):
    if path=="src/Inagaki/GameAudioCamera.cpp":
        s=s.replace("if (ShoreSoundMgr::smStart)", "if (ShoreSoundMgr::smStart && ShoreSoundMgr::getAudience())")
        return s.replace("    ShoreSoundMgr::getAudience()->setMaxChannels", "    if(ShoreSoundMgr::getAudience())ShoreSoundMgr::getAudience()->setMaxChannels")
    if path!='src/Kaneshige/THP/THPPlayer.c':return s
    s=s.replace('static s16 SoundBuffer[2][1120]', 'static s16 SoundBuffer[2][1600]')
    s=s.replace('static void initAudio()', '''extern "C" void ddMovieClock(s16 *(*provider)(s32));
static void initAudio()''')
    # Keep the reader alive only during playback. Stop the timer before
    # dismantling the decoder queues or releasing the backing allocation.
    s=s.replace('    JASDriver::registerMixCallback(nullptr,','    ddMovieClock(nullptr);\n    JASDriver::registerMixCallback(nullptr,')
    s=s.replace('        ActivePlayer.state = 2;','''        if(ActivePlayer.audioExist){
            initAudio();
            ddMovieClock(audioCallback);
        }
        ActivePlayer.state = 2;''',1)
    s=s.replace('        VISetPostRetraceCallback(OldVIPostCallback);','        quitAudio();\n        VISetPostRetraceCallback(OldVIPostCallback);')
    s=s.replace('            AudioDecodeThreadCancel();\n            quitAudio();','            AudioDecodeThreadCancel();')
    # Main::getMasterVolumeValue() has no return in the recovered source.
    s=s.replace('GetGameAudioMain()->getTHPOptionVolume()', '0.5f')
    s=s.replace('    BOOL enable = OSEnableInterrupts();','    BOOL enable = OSDisableInterrupts();')
    s=s.replace('            } while ((sampleNum = ActivePlayer.playAudioBuffer->validSample) == 0);','''                sampleNum=ActivePlayer.playAudioBuffer->validSample;
                if(!sampleNum){
                    PushFreeAudioBuffer(ActivePlayer.playAudioBuffer);
                    ActivePlayer.playAudioBuffer=NULL;
                }
            } while (!sampleNum);''')
    return s
