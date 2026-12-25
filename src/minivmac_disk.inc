// LittleFS disk I/O, included by the Arduino bridge and byte-array regression.
static constexpr size_t kDiskCacheSize = 4096;

struct ArduinoFileState
{
    fs::File File;
    uint32_t Position;
    uint32_t CacheStart;
    size_t CacheLength;
    bool CacheValid;
    uint8_t Cache[kDiskCacheSize];
};

size_t ArduinoAPI_read(void *Buffer, size_t Size, size_t Nmemb, ArduinoFile Handle)
{
    if (!Handle || !Buffer || Size == 0 || Nmemb == 0 ||
        Nmemb > (SIZE_MAX / Size))
    {
        return 0;
    }

    ArduinoFileState *State = (ArduinoFileState *)Handle;
    uint8_t *Destination = (uint8_t *)Buffer;
    const size_t BytesRequested = Size * Nmemb;
    size_t BytesRead = 0;
#ifdef MINIVMAC_PROFILE
    uint64_t ProfileCacheHitBytes = 0;
    uint64_t ProfileFilesystemReadBytes = 0;
    uint32_t ProfileCacheMisses = 0;
    bool ProfileCacheJustFilled = false;
#endif

    xSemaphoreTake(FileSystemLock, portMAX_DELAY);
    while (BytesRead < BytesRequested)
    {
        if (State->CacheValid &&
            State->Position >= State->CacheStart &&
            State->Position < State->CacheStart + State->CacheLength)
        {
            const size_t CacheOffset = State->Position - State->CacheStart;
            const size_t CacheAvailable = State->CacheLength - CacheOffset;
            const size_t Remaining = BytesRequested - BytesRead;
            const size_t CopyLength =
                (CacheAvailable < Remaining) ? CacheAvailable : Remaining;

            memcpy(Destination + BytesRead, State->Cache + CacheOffset, CopyLength);
#ifdef MINIVMAC_PROFILE
            if (!ProfileCacheJustFilled)
                ProfileCacheHitBytes += CopyLength;
            ProfileCacheJustFilled = false;
#endif
            State->Position += CopyLength;
            BytesRead += CopyLength;
            continue;
        }

        const size_t Remaining = BytesRequested - BytesRead;
        if (Remaining >= kDiskCacheSize)
        {
            State->CacheValid = false;
            if (!State->File.seek(State->Position, fs::SeekSet))
                break;

            const size_t DirectRead =
                State->File.read(Destination + BytesRead, Remaining);
#ifdef MINIVMAC_PROFILE
            ProfileFilesystemReadBytes += DirectRead;
            ProfileCacheJustFilled = false;
#endif
            State->Position += DirectRead;
            BytesRead += DirectRead;
            if (DirectRead == 0)
                break;
            continue;
        }

        const uint32_t CacheStart =
            State->Position - (State->Position % kDiskCacheSize);
        if (!State->File.seek(CacheStart, fs::SeekSet))
            break;

        State->CacheStart = CacheStart;
        State->CacheLength = State->File.read(State->Cache, kDiskCacheSize);
#ifdef MINIVMAC_PROFILE
        ProfileFilesystemReadBytes += State->CacheLength;
        ++ProfileCacheMisses;
        ProfileCacheJustFilled = true;
#endif
        State->CacheValid =
            (State->Position - CacheStart) < State->CacheLength;
        if (!State->CacheValid)
            break;
    }
    xSemaphoreGive(FileSystemLock);
#ifdef MINIVMAC_PROFILE
    EmulatorProfileAddDiskRead(
        ProfileCacheHitBytes,
        ProfileFilesystemReadBytes,
        ProfileCacheMisses);
#endif

    return BytesRead / Size;
}

size_t ArduinoAPI_write(const void *Buffer, size_t Size, size_t Nmemb, ArduinoFile Handle)
{
    size_t ElementsWritten = 0;
#ifdef MINIVMAC_PROFILE
    size_t ProfileBytesWritten = 0;
#endif

    if (Handle && Buffer && Size > 0 && Nmemb > 0 &&
        Nmemb <= (SIZE_MAX / Size))
    {
        ArduinoFileState *State = (ArduinoFileState *)Handle;
        const size_t BytesRequested = Size * Nmemb;
        xSemaphoreTake(FileSystemLock, portMAX_DELAY);
        State->CacheValid = false;
        if (State->File.seek(State->Position, fs::SeekSet))
        {
            const size_t BytesWritten =
                State->File.write((const uint8_t *)Buffer, BytesRequested);
#ifdef MINIVMAC_PROFILE
            ProfileBytesWritten = BytesWritten;
#endif
            State->Position += BytesWritten;
            ElementsWritten = BytesWritten / Size;
        }
        xSemaphoreGive(FileSystemLock);
    }
#ifdef MINIVMAC_PROFILE
    if (ProfileBytesWritten > 0)
        EmulatorProfileAddDiskWrite(ProfileBytesWritten);
#endif

    return ElementsWritten;
}
