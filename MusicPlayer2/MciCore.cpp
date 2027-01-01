#include "stdafx.h"
#include "MciCore.h"
#include <digitalv.h>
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
    mciSendCommandW = (_mciSendCommandW)::GetProcAddress(m_dll_module, "mciSendCommandW");
    mciGetErrorStringW = (_mciGetErrorStringW)::GetProcAddress(m_dll_module, "mciGetErrorStringW");
    //判断是否成功
    rtn &= (mciSendCommandW != nullptr);
    rtn &= (mciGetErrorStringW != nullptr);
    return rtn;
}

MCIERROR CMciCore::SendMciCommand(UINT msg, DWORD_PTR flags, DWORD_PTR param)
{
    if (m_mci_id == 0)
        return MCIERR_INVALID_DEVICE_ID;
    return mciSendCommandW(m_mci_id, msg, flags, param);
}

MCIERROR CMciCore::QueryMciStatus(MCIDEVICEID dev_id, DWORD item, DWORD_PTR& value)
{
    value = 0;
    if (dev_id == 0)
        return MCIERR_INVALID_DEVICE_ID;
    MCI_STATUS_PARMS status_parms{};
    status_parms.dwItem = item;
    MCIERROR err = mciSendCommandW(dev_id, MCI_STATUS, MCI_STATUS_ITEM, (DWORD_PTR)&status_parms);
    if (err == 0)
        value = status_parms.dwReturn;
    return err;
}

MCIERROR CMciCore::OpenMciDevice(const std::wstring& file_path, MCIDEVICEID& dev_id)
{
    dev_id = 0;
    MCI_OPEN_PARMSW open_parms{};
    open_parms.lpstrElementName = file_path.c_str();
    MCIERROR err = mciSendCommandW(0, MCI_OPEN, MCI_OPEN_ELEMENT, (DWORD_PTR)&open_parms);
    if (err == 0)
        dev_id = open_parms.wDeviceID;
    return err;
}

MCIERROR CMciCore::CloseMciDevice(MCIDEVICEID dev_id)
{
    if (dev_id == 0)
        return 0;
    return mciSendCommandW(dev_id, MCI_CLOSE, 0, 0);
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
        if (m_mci_id != 0)
        {
            mciSendCommandW(m_mci_id, MCI_CLOSE, 0, 0);
            m_mci_id = 0;
        }
        m_error_code = OpenMciDevice(m_file_path, m_mci_id);
        m_wine_has_pending_pos = false;

        //获取MIDI信息
        if (IsMidi() && m_mci_id != 0)
        {
            DWORD_PTR length = 0;
            m_error_code = QueryMciStatus(m_mci_id, MCI_STATUS_LENGTH, length);
            m_midi_info.midi_length = static_cast<int>(length) / 4;
            DWORD_PTR tempo = 0;
            m_error_code = QueryMciStatus(m_mci_id, MCI_SEQ_STATUS_TEMPO, tempo);
            m_midi_info.speed = static_cast<int>(tempo);
            if(m_midi_info.speed > 0)
                m_midi_info.tempo = 60000000 / m_midi_info.speed;
        }
    }

}

void CMciCore::Close()
{
    if (m_success)
    {
        if (m_mci_id != 0)
        {
            m_error_code = CloseMciDevice(m_mci_id);
            m_mci_id = 0;
        }
        m_wine_has_pending_pos = false;
        m_playing = PS_STOPED;
    }
}

void CMciCore::Play()
{
    if (m_success)
    {
        if (CWinVersionHelper::IsWine() && m_wine_has_pending_pos)
        {
            //Wine的mciqtz在MCI_PAUSE后可能把位置错误地向前推进，再次resume会令进度显示与音频错开。
            //恢复播放时不用resume，而是用play from回到暂停或定位前记录的位置。
            MCI_PLAY_PARMS play_parms{};
            play_parms.dwFrom = m_wine_pending_pos;
            m_error_code = SendMciCommand(MCI_PLAY, MCI_FROM, (DWORD_PTR)&play_parms);
            m_wine_has_pending_pos = false;
        }
        else
        {
            DWORD play_mode = GetMciPlayMode();
            if (play_mode == MCI_MODE_PAUSE)
            {
                MCI_GENERIC_PARMS pause_parms{};
                m_error_code = SendMciCommand(MCI_RESUME, 0, (DWORD_PTR)&pause_parms);
            }
            else
            {
                MCI_PLAY_PARMS play_parms{};
                m_error_code = SendMciCommand(MCI_PLAY, 0, (DWORD_PTR)&play_parms);
            }
        }
        m_playing = PS_PLAYING;
    }
}

void CMciCore::Pause()
{
    if (m_success)
    {
        if (CWinVersionHelper::IsWine() && m_playing == PS_PLAYING)
        {
            //必须在发送MCI_PAUSE之前读取位置：Wine在暂停后返回的位置可能已经错误增加
            DWORD_PTR pos = 0;
            QueryMciStatus(m_mci_id, MCI_STATUS_POSITION, pos);
            m_wine_pending_pos = static_cast<DWORD>(pos);
            m_wine_has_pending_pos = true;
        }
        MCI_GENERIC_PARMS pause_parms{};
        m_error_code = SendMciCommand(MCI_PAUSE, 0, (DWORD_PTR)&pause_parms);
        m_playing = PS_PAUSED;
    }
}

void CMciCore::Stop()
{
    if (m_success)
    {
        MCI_GENERIC_PARMS stop_parms{};
        m_error_code = SendMciCommand(MCI_STOP, 0, (DWORD_PTR)&stop_parms);
        m_playing = PS_STOPED;
        SetCurPosition(0);
    }
}

void CMciCore::SetVolume(int volume)
{
    if (m_success && !IsMidi())
    {
        MCI_DGV_SETAUDIO_PARMSW setaudio_parms{};
        setaudio_parms.dwItem = MCI_DGV_SETAUDIO_VOLUME;
        setaudio_parms.dwValue = volume * 10;       //设置音量100%时为1000
        m_error_code = SendMciCommand(MCI_SETAUDIO, MCI_DGV_SETAUDIO_ITEM | MCI_DGV_SETAUDIO_VALUE, (DWORD_PTR)&setaudio_parms);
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
    DWORD_PTR position = 0;
    m_error_code = QueryMciStatus(m_mci_id, MCI_STATUS_POSITION, position);
    if (position != 0)
        return false;
    DWORD mode = GetMciPlayMode();
    return mode == MCI_MODE_STOP;
}

int CMciCore::GetCurPosition()
{
    if (m_success)
    {
        if (CWinVersionHelper::IsWine() && m_playing != PS_PLAYING && m_wine_has_pending_pos && !IsMidi())
            return static_cast<int>(m_wine_pending_pos);
        DWORD_PTR position = 0;
        m_error_code = QueryMciStatus(m_mci_id, MCI_STATUS_POSITION, position);
        int cur_position = static_cast<int>(position);
        if(IsMidi())        //如果是MIDI，MCI获取到的长度并不是毫秒数，而是MIDI的节拍数
        {
            m_midi_info.midi_position = cur_position / 4;
            cur_position = cur_position * m_midi_info.speed;
        }
        return cur_position;
    }
    return 0;
}

int CMciCore::GetSongLength()
{
    if (m_success)
    {
        return GetMciSongLength(m_mci_id);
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

        DWORD mci_position = static_cast<DWORD>(position);
        if (CWinVersionHelper::IsWine())
        {
            //Wine的MCI驱动不支持seek命令（会返回错误并中断当前播放），但支持play ... from N。
            if (m_playing == PS_PLAYING)
            {
                MCI_PLAY_PARMS play_parms{};
                play_parms.dwFrom = mci_position;
                m_error_code = SendMciCommand(MCI_PLAY, MCI_FROM, (DWORD_PTR)&play_parms);
            }
            else
            {
                //暂停/停止状态下不立即操作设备（避免MCI_PAUSE引起的位置漂移），只记录目标位置，恢复播放时用play from
                m_wine_pending_pos = mci_position;
                m_wine_has_pending_pos = true;
                m_error_code = 0;
            }
        }
        else
        {
            MCI_SEEK_PARMS seek_parms{};
            seek_parms.dwTo = mci_position;
            m_error_code = SendMciCommand(MCI_SEEK, MCI_TO, (DWORD_PTR)&seek_parms);		//定位到新的位置
            if (m_playing == PS_PLAYING)
            {
                MCI_PLAY_PARMS play_parms{};
                m_error_code = SendMciCommand(MCI_PLAY, 0, (DWORD_PTR)&play_parms);		//继续播放
            }
        }

    }
}

void CMciCore::GetAudioInfo(const wchar_t* file_path, AudioInfo* audio_info, AudioTag* audio_tag)
{
    if (m_success && audio_info != nullptr)
    {
        std::wstring file = file_path;
        MCIDEVICEID dev_id = 0;
        bool own_device = true;
        m_error_code = OpenMciDevice(file, dev_id);
        if (dev_id == 0 && m_mci_id != 0 && file == m_file_path)
        {
            //当前正在播放的文件可能已经被占用，无法再次打开时直接查询已打开的设备
            dev_id = m_mci_id;
            own_device = false;
        }
        if (dev_id != 0)
        {
            DWORD_PTR length = 0;
            m_error_code = QueryMciStatus(dev_id, MCI_STATUS_LENGTH, length);
            audio_info->length = static_cast<int>(length);
            audio_info->bitrate = GetMciBitrate(dev_id);
            if (own_device)
                m_error_code = CloseMciDevice(dev_id);
        }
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
        DWORD_PTR position = 0;
        m_error_code = QueryMciStatus(m_mci_id, MCI_STATUS_POSITION, position);
        m_midi_info.midi_position = static_cast<int>(position) / 4;
    }
}

int CMciCore::GetMciSongLength(MCIDEVICEID dev_id)
{
    DWORD_PTR length_value = 0;
    m_error_code = QueryMciStatus(dev_id, MCI_STATUS_LENGTH, length_value);		//获取当前歌曲的长度
    int length = static_cast<int>(length_value);
    if (IsMidi())
    {
        m_midi_info.midi_length = length / 4;
        if (m_midi_info.speed > 0)
            length = length * m_midi_info.speed;
    }
    return length;
}

int CMciCore::GetMciBitrate(MCIDEVICEID dev_id)
{
    //waveaudio 的 bytespersec 状态项是 MCI_WAVE_STATUS_AVGBYTESPERSEC；
    //数字视频/MPEG 类设备（Windows 下 mp3/wma 通常走这类 MCI 驱动）用 MCI_DGV_STATUS_AVGBYTESPERSEC。
    DWORD_PTR bytes_per_sec = 0;
    m_error_code = QueryMciStatus(dev_id, MCI_WAVE_STATUS_AVGBYTESPERSEC, bytes_per_sec);
    if (m_error_code != 0 || bytes_per_sec == 0)
    {
        DWORD_PTR dgv_bytes_per_sec = 0;
        MCIERROR dgv_err = QueryMciStatus(dev_id, MCI_DGV_STATUS_AVGBYTESPERSEC, dgv_bytes_per_sec);
        if (dgv_err == 0)
        {
            m_error_code = dgv_err;
            bytes_per_sec = dgv_bytes_per_sec;
        }
    }
    int bitrate = static_cast<int>(bytes_per_sec);
    bitrate = bitrate * 8 / 1000;
    return bitrate;
}

DWORD CMciCore::GetMciPlayMode()
{
    DWORD_PTR mode = 0;
    m_error_code = QueryMciStatus(m_mci_id, MCI_STATUS_MODE, mode);
    return static_cast<DWORD>(mode);
}
