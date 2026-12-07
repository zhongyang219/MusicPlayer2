#include "stdafx.h"
#include "AutoLyricDownload.h"
#include "COSUPlayerHelper.h"
#include "FilePathHelper.h"
#include "Lyric.h"
#include "LyricMatch.h"
#include "MusicPlayer2.h"
#include "NeteaseLyricDownload.h"
#include "QQMusicLyricDownload.h"
#include "SongInfo.h"
#include "SongInfoHelper.h"
#include "nlohmann/json.hpp"
#include <atomic>
#include <cmath>
#include <ctime>

namespace AutoLyricDownload
{
    namespace
    {
        using nlohmann::json;
        constexpr Source Sources[] = { Source::LRCLIB, Source::QQMusic, Source::NetEase };
        constexpr DWORD RequestTimeoutMs = 5000;

        CLyricDownloadCommon& Provider(Source source)
        {
            static CNeteaseLyricDownload netease;
            static CQQMusicLyricDownload qq_music;
            if (source == Source::QQMusic)
                return qq_music;
            return netease;
        }

        wstring JsonText(const json& object, const char* key)
        {
            const auto value = object.find(key);
            if (value == object.end() || !value->is_string())
                return {};
            return CCommon::StrToUnicode(value->get_ref<const std::string&>(), CodeType::UTF8);
        }

        int SearchLrclib(const wstring& title, const wstring& artist, std::vector<Item>& items)
        {
            static std::atomic<std::time_t> retry_at{};
            if (std::time(nullptr) < retry_at.load())
                return CInternetCommon::FAILURE;

            wstring url = L"https://lrclib.net/api/search?track_name=" + CInternetCommon::URLEncode(title);
            if (!artist.empty())
                url += L"&artist_name=" + CInternetCommon::URLEncode(artist);
            wstring response;
            DWORD status{}, retry_after{};
            int result = CInternetCommon::SendHttpRequest(false, url, response, {},
                L"User-Agent: MusicPlayer2/" APP_VERSION L" (https://github.com/mintcrystal/MusicPlayer2)",
                false, RequestTimeoutMs, &status, &retry_after);
            if (status == 429)
                retry_at.store(std::time(nullptr) + (retry_after == 0 ? 60 : retry_after));
            if (result != CInternetCommon::SUCCESS)
                return result;

            const auto records = json::parse(response, nullptr, false);
            if (!records.is_array())
                return CInternetCommon::FAILURE;

            for (const auto& record : records)
            {
                if (!record.is_object() || !record.contains("id") || !record["id"].is_number_integer())
                    continue;
                Item item;
                item.synced_lyrics = JsonText(record, "syncedLyrics");
                if (item.synced_lyrics.empty())
                    continue;
                item.id = std::to_wstring(record["id"].get<long long>());
                item.title = JsonText(record, "trackName");
                item.artist = JsonText(record, "artistName");
                item.album = JsonText(record, "albumName");
                if (record.contains("duration") && record["duration"].is_number())
                {
                    const double seconds = record["duration"].get<double>();
                    if (seconds > 0 && seconds <= 3600)
                        item.duration = static_cast<int>(std::lround(seconds * 1000));
                }
                item.source = Source::LRCLIB;
                items.push_back(std::move(item));
            }
            return CInternetCommon::SUCCESS;
        }

        int SearchSource(Source source, const SongInfo& song, std::vector<Item>& items, int result_count)
        {
            wstring title = song.title;
            if (song.IsTitleEmpty())
                title = CFilePathHelper(song.GetFileName()).ReplaceFileExtension(nullptr);
            const wstring artist = song.IsArtistEmpty() ? wstring{} : song.GetFirstArtist();
            if (title.empty())
                return CInternetCommon::SUCCESS;
            if (source == Source::LRCLIB)
                return SearchLrclib(title, artist, items);

            auto& provider = Provider(source);
            const wstring keyword = artist.empty() ? title : artist + L' ' + title;
            wstring response;
            DWORD status{};
            int result = CInternetCommon::SendHttpRequest(source == Source::NetEase,
                provider.GetSearchUrl(CInternetCommon::URLEncode(keyword), result_count),
                response, {}, {}, false, RequestTimeoutMs, &status);
            if (result == CInternetCommon::SUCCESS)
            {
                provider.DisposeSearchResult(items, response, result_count);
                for (auto& item : items)
                    item.source = source;
            }
            return result;
        }

        bool ArtistsMatch(const SongInfo& song, const wstring& online_artist)
        {
            using LyricMatch::NormalizeName;
            if (NormalizeName(song.artist) == NormalizeName(online_artist))
                return true;

            SongInfo candidate;
            candidate.artist = online_artist;
            std::vector<wstring> local, online;
            song.GetArtistList(local);
            candidate.GetArtistList(online);
            if (local.empty() || local.size() != online.size())
                return false;
            std::transform(local.begin(), local.end(), local.begin(), NormalizeName);
            std::transform(online.begin(), online.end(), online.begin(), NormalizeName);
            return std::is_permutation(local.begin(), local.end(), online.begin());
        }

        bool IsTimed(const CLyrics& lyrics)
        {
            return lyrics.GetAllLyricText().find_first_not_of(L" \t\r\n") != wstring::npos;
        }
    }

    const wchar_t* SourceName(Source source)
    {
        switch (source)
        {
        case Source::LRCLIB: return L"LRCLIB";
        case Source::QQMusic: return theApp.m_str_table.LoadText(L"TXT_OPT_DATA_QQ_MUSIC").c_str();
        default: return theApp.m_str_table.LoadText(L"TXT_OPT_DATA_NETEASE_CLOUD_MUSIC").c_str();
        }
    }

    wstring OnlineUrl(const Item& item)
    {
        if (item.source == Source::LRCLIB)
            return L"https://lrclib.net/api/get/" + item.id;
        return Provider(item.source).GetOnlineUrl(item.id);
    }

    wstring OutputPath(const SongInfo& song, bool save_to_song_folder)
    {
        const auto folder = theApp.m_lyric_setting_data.AbsoluteLyricPath();
        const bool use_lyric_folder = !save_to_song_folder && CCommon::FolderExist(folder);
        const auto directory = use_lyric_folder ? folder : CFilePathHelper(song.file_path).GetDir();
        wstring name;
        if (song.is_cue || COSUPlayerHelper::IsOsuFile(song.file_path) || use_lyric_folder)
        {
            name = CSongInfoHelper::GetDisplayStr(song, DF_ARTIST_TITLE);
            CCommon::FileNameNormalize(name);
        }
        else
        {
            name = CFilePathHelper(song.GetFileName()).ReplaceFileExtension(nullptr);
        }
        return directory + name + L".lrc";
    }

    bool SaveNewFile(const wstring& path, const wstring& lyrics, CodeType code_type, bool* char_cannot_convert)
    {
        const std::string bytes = CCommon::UnicodeToStr(lyrics, code_type, char_cannot_convert);
        const HANDLE file = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (file == INVALID_HANDLE_VALUE)
            return false;
        DWORD written{};
        const bool success = WriteFile(file, bytes.data(), static_cast<DWORD>(bytes.size()), &written, nullptr)
            && written == bytes.size();
        CloseHandle(file);
        if (!success)
            DeleteFileW(path.c_str());
        return success;
    }

    int BestMatch(const SongInfo& song, const std::vector<Item>& items)
    {
        using LyricMatch::NormalizeName;
        if (song.IsTitleEmpty() || song.IsArtistEmpty() || song.length().toInt() <= 0)
            return -1;
        const auto title = NormalizeName(song.title);
        const auto album = song.IsAlbumEmpty() ? wstring{} : NormalizeName(song.album);
        const int duration = song.length().toInt();
        int best = -1;
        bool best_album_match = false;
        int best_difference = LyricMatch::DurationToleranceMs + 1;

        for (size_t index = 0; index < items.size(); ++index)
        {
            const auto& item = items[index];
            if (item.id.empty() || !LyricMatch::DurationMatches(duration, item.duration) ||
                title.empty() || title != NormalizeName(item.title) || NormalizeName(item.artist).empty() ||
                !ArtistsMatch(song, item.artist))
                continue;

            const bool album_match = !album.empty() && album == NormalizeName(item.album);
            const int difference = std::abs(duration - item.duration);
            if (best == -1 || album_match > best_album_match ||
                (album_match == best_album_match && difference < best_difference))
            {
                best = static_cast<int>(index);
                best_album_match = album_match;
                best_difference = difference;
            }
        }
        return best;
    }

    bool Search(const SongInfo& song, std::vector<Item>& items, int result_count,
                const std::function<bool()>& canceled)
    {
        bool reached_source = false;
        for (Source source : Sources)
        {
            if (canceled())
                break;
            std::vector<Item> candidates;
            if (SearchSource(source, song, candidates, result_count) == CInternetCommon::SUCCESS)
            {
                reached_source = true;
                for (auto& candidate : candidates)
                    items.push_back(std::move(candidate));
            }
        }
        return reached_source;
    }

    DownloadResult Download(const Item& item, bool translate, bool translation_on_same_line, wstring& lyrics)
    {
        lyrics.clear();
        wstring lrc = item.synced_lyrics;
        wstring translation;
        if (item.source != Source::LRCLIB)
        {
            wstring response;
            if (!Provider(item.source).DownloadLyric(item.id, response, true))
                return DR_NETWORK_ERROR;

            const auto data = json::parse(response, nullptr, false);
            if (!data.is_object())
                return DR_NETWORK_ERROR;
            if (item.source == Source::QQMusic)
            {
                lrc = JsonText(data, "lyric");
                if (translate)
                    translation = JsonText(data, "trans");
            }
            else
            {
                const auto original = data.find("lrc");
                if (original != data.end())
                    lrc = JsonText(*original, "lyric");
                const auto translated = data.find("tlyric");
                if (translate && translated != data.end())
                    translation = JsonText(*translated, "lyric");
            }
        }

        if (lrc.empty())
            return DR_DOWNLOAD_ERROR;

        CLyricDownloadCommon::AddLyricTag(lrc, item.id, item.title, item.artist, item.album);
        CLyrics parsed;
        parsed.LyricsFromRowString(lrc);
        if (!IsTimed(parsed))
            return DR_DOWNLOAD_ERROR;
        if (!translation.empty())
        {
            CLyrics bilingual;
            bilingual.LyricsFromRowString(lrc + L"\r\n" + translation);
            lyrics = bilingual.GetLyricsString2(translation_on_same_line, CLyrics::LyricType::LY_LRC);
            return DR_SUCCESS;
        }
        lyrics = parsed.GetLyricsString2(translation_on_same_line, CLyrics::LyricType::LY_LRC);
        return DR_SUCCESS;
    }

    DownloadResult Find(const SongInfo& song, bool translate, bool translation_on_same_line, wstring& lyrics,
                        const std::function<bool()>& canceled)
    {
        lyrics.clear();
        if (song.IsTitleEmpty() || song.IsArtistEmpty() || song.length().toInt() <= 0)
            return DR_DOWNLOAD_ERROR;

        bool network_error = false;
        for (Source source : Sources)
        {
            if (canceled())
                break;
            std::vector<Item> items;
            if (SearchSource(source, song, items, 20) != CInternetCommon::SUCCESS)
            {
                network_error = true;
                continue;
            }
            // Limit the work for duplicate releases with nearly identical timings.
            for (int attempt = 0; attempt < 3 && !canceled(); ++attempt)
            {
                const int selected = BestMatch(song, items);
                if (selected < 0)
                    break;
                const auto result = Download(items[selected], translate, translation_on_same_line, lyrics);
                if (result == DR_SUCCESS)
                    return result;
                if (result == DR_NETWORK_ERROR)
                {
                    network_error = true;
                    break;
                }
                items.erase(items.begin() + selected);
            }
        }
        return network_error ? DR_NETWORK_ERROR : DR_DOWNLOAD_ERROR;
    }
}
