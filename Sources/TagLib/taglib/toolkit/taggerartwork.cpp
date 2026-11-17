#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include <aifffile.h>
#include <attachedpictureframe.h>
#include <fileref.h>
#include <flacfile.h>
#include <flacpicture.h>
#include <id3v2header.h>
#include <id3v2tag.h>
#include <mpegfile.h>
#include <tbytevector.h>
#include <tfile.h>
#include <tstring.h>

extern "C" {

struct TTArtworkRecord {
    uint8_t type;
    char *mimeType;
    char *description;
    unsigned char *data;
    int32_t dataSize;
    int32_t width;
    int32_t height;
    int32_t colorDepth;
    int32_t indexedColorCount;
};

struct TTArtworkCollection {
    TTArtworkRecord *items;
    int32_t count;
};

int32_t TTArtworkReadCollection(
    const char *path,
    TTArtworkCollection *collection,
    char **error
);

int32_t TTArtworkWriteCollection(
    const char *path,
    const TTArtworkCollection *collection,
    char **error
);

void TTArtworkFreeCollection(TTArtworkCollection *collection);
void TTArtworkFreeError(char *error);

}

namespace {

void setError(char **error, const char *message) {
    if(error == nullptr) { return; }
    const size_t length = std::strlen(message);
    *error = static_cast<char *>(std::malloc(length + 1));
    if(*error != nullptr) { std::memcpy(*error, message, length + 1); }
}

char *copyString(const TagLib::String &value) {
    const std::string text = value.to8Bit(true);
    char *copy = static_cast<char *>(std::malloc(text.size() + 1));
    if(copy != nullptr) { std::memcpy(copy, text.c_str(), text.size() + 1); }
    return copy;
}

void freeRecord(TTArtworkRecord &record) {
    std::free(record.mimeType);
    std::free(record.description);
    std::free(record.data);
    std::memset(&record, 0, sizeof(record));
}

bool fillRecord(
    TTArtworkRecord &record,
    uint8_t type,
    const TagLib::String &mimeType,
    const TagLib::String &description,
    const TagLib::ByteVector &data,
    int width = 0,
    int height = 0,
    int colorDepth = 0,
    int numColors = 0
) {
    record.type = type;
    record.mimeType = copyString(mimeType);
    record.description = copyString(description);
    record.dataSize = static_cast<int32_t>(data.size());
    record.data = static_cast<unsigned char *>(std::malloc(data.size()));
    if(record.mimeType == nullptr || record.description == nullptr || record.data == nullptr) {
        freeRecord(record);
        return false;
    }
    std::memcpy(record.data, data.data(), data.size());
    record.width = width;
    record.height = height;
    record.colorDepth = colorDepth;
    record.indexedColorCount = numColors;
    return true;
}

TagLib::ID3v2::Tag *id3Tag(TagLib::File *file, bool create) {
    if(auto *mpeg = dynamic_cast<TagLib::MPEG::File *>(file)) {
        return mpeg->ID3v2Tag(create);
    }
    if(auto *aiff = dynamic_cast<TagLib::RIFF::AIFF::File *>(file)) {
        return aiff->tag();
    }
    return nullptr;
}

// Same rule as ttMPEGSaveVersion in tvariant.cpp: keep v2.3/v2.4, new tags get v2.3.
TagLib::ID3v2::Version mpegSaveVersion(TagLib::MPEG::File &file) {
    if(!file.hasID3v2Tag()) { return TagLib::ID3v2::v3; }
    return file.ID3v2Tag()->header()->majorVersion() >= 4 ? TagLib::ID3v2::v4 : TagLib::ID3v2::v3;
}

std::vector<TagLib::ID3v2::AttachedPictureFrame *> id3Pictures(TagLib::ID3v2::Tag *tag) {
    std::vector<TagLib::ID3v2::AttachedPictureFrame *> result;
    if(tag == nullptr) { return result; }
    for(auto *frame : tag->frameList("APIC")) {
        if(auto *picture = dynamic_cast<TagLib::ID3v2::AttachedPictureFrame *>(frame)) {
            result.push_back(picture);
        }
    }
    return result;
}

bool copyID3Pictures(
    const std::vector<TagLib::ID3v2::AttachedPictureFrame *> &pictures,
    TTArtworkCollection *collection
) {
    if(pictures.empty()) { return true; }
    collection->items = static_cast<TTArtworkRecord *>(
        std::calloc(pictures.size(), sizeof(TTArtworkRecord))
    );
    if(collection->items == nullptr) { return false; }

    for(size_t index = 0; index < pictures.size(); ++index) {
        const auto *picture = pictures[index];
        if(!fillRecord(
            collection->items[index],
            static_cast<uint8_t>(picture->type()),
            picture->mimeType(),
            picture->description(),
            picture->picture()
        )) {
            collection->count = static_cast<int32_t>(index);
            TTArtworkFreeCollection(collection);
            return false;
        }
        collection->count = static_cast<int32_t>(index + 1);
    }
    return true;
}

bool copyFLACPictures(
    const TagLib::List<TagLib::FLAC::Picture *> &pictures,
    TTArtworkCollection *collection
) {
    if(pictures.isEmpty()) { return true; }
    collection->items = static_cast<TTArtworkRecord *>(
        std::calloc(pictures.size(), sizeof(TTArtworkRecord))
    );
    if(collection->items == nullptr) { return false; }

    int32_t index = 0;
    for(const auto *picture : pictures) {
        if(!fillRecord(
            collection->items[index],
            static_cast<uint8_t>(picture->type()),
            picture->mimeType(),
            picture->description(),
            picture->data(),
            picture->width(),
            picture->height(),
            picture->colorDepth(),
            picture->numColors()
        )) {
            collection->count = index;
            TTArtworkFreeCollection(collection);
            return false;
        }
        collection->count = ++index;
    }
    return true;
}

TagLib::ByteVector pictureData(const TTArtworkRecord &record) {
    return TagLib::ByteVector(
        reinterpret_cast<const char *>(record.data),
        static_cast<unsigned int>(record.dataSize)
    );
}

bool validCollection(const TTArtworkCollection *collection) {
    for(int32_t index = 0; index < collection->count; ++index) {
        if(collection->items[index].data == nullptr || collection->items[index].dataSize <= 0) {
            return false;
        }
    }
    return true;
}

void writeID3Pictures(TagLib::ID3v2::Tag *tag, const TTArtworkCollection *collection) {
    tag->removeFrames("APIC");
    for(int32_t index = 0; index < collection->count; ++index) {
        const TTArtworkRecord &record = collection->items[index];
        auto *picture = new TagLib::ID3v2::AttachedPictureFrame();
        const TagLib::String description(
            record.description == nullptr ? "" : record.description,
            TagLib::String::UTF8
        );
        // Latin-1 when it fits, so pictures written back unchanged keep their bytes
        // (UTF-8 descriptions are re-encoded as UTF-16 in ID3v2.3).
        picture->setTextEncoding(description.isLatin1() ? TagLib::String::Latin1 : TagLib::String::UTF8);
        picture->setType(static_cast<TagLib::ID3v2::AttachedPictureFrame::Type>(record.type));
        picture->setMimeType(TagLib::String(record.mimeType == nullptr ? "" : record.mimeType));
        picture->setDescription(description);
        picture->setPicture(pictureData(record));
        tag->addFrame(picture);
    }
}

void writeFLACPictures(TagLib::FLAC::File *file, const TTArtworkCollection *collection) {
    file->removePictures();
    for(int32_t index = 0; index < collection->count; ++index) {
        const TTArtworkRecord &record = collection->items[index];
        auto *picture = new TagLib::FLAC::Picture();
        picture->setType(static_cast<TagLib::FLAC::Picture::Type>(record.type));
        picture->setMimeType(TagLib::String(record.mimeType == nullptr ? "" : record.mimeType));
        picture->setDescription(TagLib::String(
            record.description == nullptr ? "" : record.description,
            TagLib::String::UTF8
        ));
        picture->setData(pictureData(record));
        picture->setWidth(record.width);
        picture->setHeight(record.height);
        picture->setColorDepth(record.colorDepth);
        picture->setNumColors(record.indexedColorCount);
        file->addPicture(picture);
    }

    // Some tools prepend a (non-standard) ID3v2 tag to FLAC files so macOS Finder can
    // show cover art, since Finder ignores native FLAC PICTURE blocks. TagLib preserves
    // that tag verbatim on save, so without this its APIC frames would keep showing the
    // old cover. Mirror the collection into it, but never create one on clean files.
    // If this empties the tag, FLAC::File::save() removes it entirely.
    if(file->hasID3v2Tag()) {
        if(auto *id3 = file->ID3v2Tag(false)) {
            writeID3Pictures(id3, collection);
        }
    }
}

}

int32_t TTArtworkReadCollection(
    const char *path,
    TTArtworkCollection *collection,
    char **error
) {
    if(path == nullptr || collection == nullptr) {
        setError(error, "Invalid artwork read request.");
        return 0;
    }
    std::memset(collection, 0, sizeof(*collection));

    TagLib::FileRef file(path, true);
    if(file.isNull() || file.file() == nullptr) {
        setError(error, "TagLib could not open the file.");
        return 0;
    }

    bool succeeded = false;
    if(auto *flac = dynamic_cast<TagLib::FLAC::File *>(file.file())) {
        succeeded = copyFLACPictures(flac->pictureList(), collection);
    } else if(auto *tag = id3Tag(file.file(), false)) {
        succeeded = copyID3Pictures(id3Pictures(tag), collection);
    } else {
        setError(error, "This audio format does not support embedded artwork.");
        return 0;
    }

    if(!succeeded) {
        setError(error, "Unable to allocate artwork collection.");
        return 0;
    }
    return 1;
}

int32_t TTArtworkWriteCollection(
    const char *path,
    const TTArtworkCollection *collection,
    char **error
) {
    if(path == nullptr || collection == nullptr || !validCollection(collection)) {
        setError(error, "Invalid artwork collection.");
        return 0;
    }

    TagLib::FileRef file(path, true);
    if(file.isNull() || file.file() == nullptr) {
        setError(error, "TagLib could not open the file.");
        return 0;
    }

    if(auto *mpeg = dynamic_cast<TagLib::MPEG::File *>(file.file())) {
        // Keep the ID3v2 version and leave ID3v1/APE as they are: FileRef::save()
        // would upgrade to v2.4 and create an ID3v1 tag.
        const TagLib::ID3v2::Version version = mpegSaveVersion(*mpeg);
        writeID3Pictures(mpeg->ID3v2Tag(true), collection);
        if(!mpeg->save(TagLib::MPEG::File::AllTags, TagLib::File::StripNone, version, TagLib::File::DoNotDuplicate)) {
            setError(error, "TagLib failed to save artwork.");
            return 0;
        }
        return 1;
    }

    if(auto *flac = dynamic_cast<TagLib::FLAC::File *>(file.file())) {
        writeFLACPictures(flac, collection);
    } else if(auto *tag = id3Tag(file.file(), true)) {
        writeID3Pictures(tag, collection);
    } else {
        setError(error, "This audio format does not support embedded artwork.");
        return 0;
    }

    if(!file.save()) {
        setError(error, "TagLib failed to save artwork.");
        return 0;
    }
    return 1;
}

void TTArtworkFreeCollection(TTArtworkCollection *collection) {
    if(collection == nullptr) { return; }
    for(int32_t index = 0; index < collection->count; ++index) {
        freeRecord(collection->items[index]);
    }
    std::free(collection->items);
    std::memset(collection, 0, sizeof(*collection));
}

void TTArtworkFreeError(char *error) {
    std::free(error);
}
