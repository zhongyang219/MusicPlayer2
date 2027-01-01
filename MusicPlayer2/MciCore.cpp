#include "stdafx.h"
#include "MciCore.h"
#include "AudioCommon.h"
#include "MusicPlayer2.h"
#include "FilePathHelper.h"
#include "WinVersionHelper.h"


CMciCore::CMciCore()
{
    CDllLib::Init(L"winmm.dll");

    if (!IsSucceed())
    {
        const wstring& info = theApp.m_str_table.LoadText(L"LOG_MCI_INIT_FAILED");
        theApp.WriteLog(info);
    }
}


CMciCore::~CMciCore()
{
    //if (m_dll_module != NULL)
    //{
    //    FreeLibrary(m_dll_module);
    //    m_dll_module = NULL;
    //}
    CDllLib::UnInit();
}

bool CMciCore::GetFunction()
{
    bool rtn = true;
    //获取函数入口
    mciSendStringW = (_mciSendStringW)::GetProcAddress(m_dll_module, "mciSendStringW");
    mciGetErrorStringW = (_mciGetErrorStringW)::GetProcAddress(m_dll_module, "mciGetErrorStringW");
    //判断是否成功
    rtn &= (mciSendStringW != NULL);
    rtn &= (mciGetErrorStringW != NULL);
    return rtn;
}

void CMciCore::InitCore()
{
    //向支持的文件列表插入原生支持的文件格式
    CAudioCommon::m_surpported_format.clear();
    SupportedFormat format;
    format.description = theApp.m_str_table.LoadText(L"TXT_FILE_TYPE_BASE");
    format.extensions.push_back(L"mp3");
    format.extensions.push_back(L"wma");
    format.extensions.push_back(L"wav");
    format.extensions.push_back(L"mid");
    format.extensions_list = L"*.mp3;*.wma;*.wav;*.mid";
    CAudioCommon::m_surpported_format.push_back(format);
    CAudioCommon::m_all_surpported_extensions = format.extensions;

}

void CMciCore::UnInitCore()
{
    Stop();
    Close();
}

std::wstring CMciCore::GetAudioType()
{
    return std::wstring();
}

int CMciCore::GetChannels()
{
    return 0;
}

int CMciCore::GetFReq()
{
    return 0;
}

int CMciCore::GetBitrate()
{
    return 0;
}

wstring CMciCore::GetSoundFontName()
{
    return wstring();
}

void CMciCore::Open(const wchar_t * file_path)
{
    m_file_path = file_path;
    CFilePathHelper path_helper{ file_path };
    m_file_type = path_helper.GetFileExtension();
    if(m_success)
    {
        m_error_code = mciSendStringW((L"open \"" + m_file_path + L"\"").c_str(), NULL, 0, 0);

        //获取MIDI信息
        if (IsMidi())
        {
            wchar_t buff[16];
            m_error_code = mciSendStringW((L"status \"" + m_file_path + L"\" length").c_str(), buff, 15, 0);
            m_midi_info.midi_length = _wtoi(buff) / 4;
            m_error_code = mciSendStringW((L"status \"" + m_file_path + L"\" tempo").c_str(), buff, 15, 0);
            m_midi_info.speed = _wtoi(buff);
            if(m_midi_info.speed > 0)
                m_midi_info.tempo = 60000000 / m_midi_info.speed;
        }
    }

}

void CMciCore::Close()
{
    if (m_success)
    {
        m_error_code = mciSendStringW((L"close \"" + m_file_path + L"\"").c_str(), NULL, 0, 0);
        m_playing = PS_STOPED;
    }
}

void CMciCore::Play()
{
    if (m_success)
    {
        std::wstring play_mode = GetMciPlayMode();
        if (play_mode == L"paused")
            m_error_code = mciSendStringW((L"resume \"" + m_file_path + L"\"").c_str(), NULL, 0, 0);
        else
            m_error_code = mciSendStringW((L"play \"" + m_file_path + L"\"").c_str(), NULL, 0, 0);
        m_playing = PS_PLAYING;
    }
}

void CMciCore::Pause()
{
    if (m_success)
    {
        m_error_code = mciSendStringW((L"pause \"" + m_file_path + L"\"").c_str(), NULL, 0, 0);
        m_playing = PS_PAUSED;
    }
}

void CMciCore::Stop()
{
    if (m_success)
    {
        m_error_code = mciSendStringW((L"stop \"" + m_file_path + L"\"").c_str(), NULL, 0, 0);
        m_playing = PS_STOPED;
        SetCurPosition(0);
    }
}

void CMciCore::SetVolume(int volume)
{
    if (m_success && !IsMidi())
    {
        wchar_t buff[16];
        _itow_s(volume * 10, buff, 10);		//设置音量100%时为1000
        m_error_code = mciSendStringW((L"setaudio \"" + m_file_path + L"\" volume to " + buff).c_str(), NULL, 0, 0);
    }
}

void CMciCore::SetSpeed(float speed)
{
}

void CMciCore::SetPitch(int pitch)
{
}

bool CMciCore::IsSpeedAvailable()
{
    return false;
}

bool CMciCore::IsPitchAvailable()
{
    return false;
}

bool CMciCore::SongIsOver()
{
    if (!m_success || m_playing != PS_PLAYING)
        return false;
    //Wine的MCI驱动在曲目播放到末尾后会把position归0（而不是像Windows那样停在总时长处），
    //同时设备模式变为stopped，因此用“位置为0且模式为stopped”来判断当前曲目已播放完毕。
    wchar_t buff[16];
    m_error_code = mciSendStringW((L"status \"" + m_file_path + L"\" position").c_str(), buff, 15, 0);
    if (_wtoi(buff) != 0)
        return false;
    std::wstring mode = GetMciPlayMode();
    return mode == L"stopped";
}

int CMciCore::GetCurPosition()
{
    if (m_success)
    {
        wchar_t buff[16];
        m_error_code = mciSendStringW((L"status \"" + m_file_path + L"\" position").c_str(), buff, 15, 0);
        int position = _wtoi(buff);
        if(IsMidi())        //如果是MIDI，MCI获取到的长度并不是毫秒数，而是MIDI的节拍数
        {
            m_midi_info.midi_position = position / 4;
            position = position * m_midi_info.speed;
        }
        return position;
    }
    return 0;
}

int CMciCore::GetSongLength()
{
    if (m_success)
    {
        return GetMciSongLength(m_file_path);
    }
    return 1;
}

void CMciCore::SetCurPosition(int position)
{
    if (m_success)
    {
        if (IsMidi())
        {
            if (m_midi_info.speed > 0)
                position = position / m_midi_info.speed;
        }

        wchar_t buff[16];
        _itow_s(position, buff, 10);
        if (CWinVersionHelper::IsWine())
        {
            //Wine的MCI驱动不支持seek命令（会返回错误并中断当前播放），但支持play ... from N。
            //播放中用play from直接定位并继续播放；暂停/停止状态下play from后立即pause，让位置停在N。
            //停止状态下位置本来就是0，不需要定位。
            if (m_playing == PS_STOPED && position == 0)
                return;
            m_error_code = mciSendStringW((L"play \"" + m_file_path + L"\" from " + buff).c_str(), NULL, 0, 0);
            if (m_playing != PS_PLAYING)
                m_error_code = mciSendStringW((L"pause \"" + m_file_path + L"\"").c_str(), NULL, 0, 0);
        }
        else
        {
            m_error_code = mciSendStringW((L"seek \"" + m_file_path + L"\" to " + buff).c_str(), NULL, 0, 0);		//定位到新的位置
            if (m_playing)
                m_error_code = mciSendStringW((L"play \"" + m_file_path + L"\"").c_str(), NULL, 0, 0);		//继续播放
        }

    }
}

void CMciCore::GetAudioInfo(const wchar_t* file_path, AudioInfo* audio_info, AudioTag* audio_tag)
{
    if (m_success && audio_info != nullptr)
    {
        m_error_code = mciSendStringW((L"open \"" + wstring(file_path) + L"\"").c_str(), NULL, 0, 0);
        wchar_t buff[16];
        m_error_code = mciSendStringW((L"status \"" + wstring(file_path) + L"\" length").c_str(), buff, 15, 0);		//获取当前歌曲的长度，并储存在buff数组里
        audio_info->length = _wtoi(buff);
        audio_info->bitrate = GetMciBitrate(file_path);

        m_error_code = mciSendStringW((L"close \"" + wstring(file_path) + L"\"").c_str(), NULL, 0, 0);
    }
}

bool CMciCore::IsMidi()
{
    return m_file_type==L"mid" || m_file_type == L"midi";
}

bool CMciCore::IsMidiConnotPlay()
{
    return false;
}

std::wstring CMciCore::GetMidiInnerLyric()
{
    return std::wstring();
}

MidiInfo CMciCore::GetMidiInfo()
{
    return m_midi_info;
}

bool CMciCore::MidiNoLyric()
{
    return true;
}

PlayingState CMciCore::GetPlayingState()
{
    return m_playing;
}

void CMciCore::ApplyEqualizer(int channel, int gain)
{
}

void CMciCore::SetReverb(int mix, int time)
{
}

void CMciCore::ClearReverb()
{
}

void CMciCore::GetFFTData(float fft_data[FFT_SAMPLE])
{
    memset(fft_data, 0, sizeof(fft_data));
}

int CMciCore::GetErrorCode()
{
    return m_error_code;
}

std::wstring CMciCore::GetErrorInfo(int error_code)
{
    wchar_t buff[128]{};
    mciGetErrorStringW(error_code, buff, sizeof(buff) / sizeof(wchar_t));		//根据错误代码获取错误信息
    return L"MCI: " + wstring(buff) + m_file_path;
}

std::wstring CMciCore::GetErrorInfo()
{
    wchar_t buff[128]{};
    mciGetErrorStringW(m_error_code, buff, sizeof(buff) / sizeof(wchar_t));
    return buff;
}

bool CMciCore::EncodeAudio(const std::wstring& src_file_path, const wstring& dest_file_path, EncodeFormat encode_format, void* encode_para, int dest_freq, EncodeAudioProc proc, int start_pos, int end_pos)
{
    return false;
}

bool CMciCore::InitEncoder()
{
    return false;
}

void CMciCore::UnInitEncoder()
{
}

bool CMciCore::IsFreqConvertAvailable()
{
    return false;
}

void CMciCore::GetMidiPosition()
{
    if (IsMidi())
    {
        wchar_t buff[16];
        m_error_code = mciSendStringW((L"status \"" + m_file_path + L"\" position").c_str(), buff, 15, 0);
        m_midi_info.midi_position = _wtoi(buff) / 4;
    }
}

int CMciCore::GetMciSongLength(const std::wstring& file_path)
{
    wchar_t buff[16];
    m_error_code = mciSendStringW((L"status \"" + file_path + L"\" length").c_str(), buff, 15, 0);		//获取当前歌曲的长度，并储存在buff数组里
    int length = _wtoi(buff);
    if (IsMidi())
    {
        m_midi_info.midi_length = length / 4;
        if (m_midi_info.speed > 0)
            length = length * m_midi_info.speed;
    }
    return length;
}

int CMciCore::GetMciBitrate(const std::wstring & file_path)
{
    wchar_t buff[16];
    m_error_code = mciSendStringW((L"status \"" + file_path + L"\" bytespersec").c_str(), buff, 15, 0);
    int bitrate = _wtoi(buff);
    bitrate = bitrate * 8 / 1000;
    return bitrate;
}

std::wstring CMciCore::GetMciPlayMode()
{
    wchar_t mode[32]{};
    m_error_code = mciSendStringW((L"status \"" + m_file_path + L"\" mode").c_str(), mode, 31, 0);
    return std::wstring(mode);
}
