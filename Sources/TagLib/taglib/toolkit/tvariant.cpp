/***************************************************************************
    copyright            : (C) 2023 by Urs Fleisch
    email                : ufleisch@users.sourceforge.net
 ***************************************************************************/

/***************************************************************************
 *   This library is free software; you can redistribute it and/or modify  *
 *   it under the terms of the GNU Lesser General Public License version   *
 *   2.1 as published by the Free Software Foundation.                     *
 *                                                                         *
 *   This library is distributed in the hope that it will be useful, but   *
 *   WITHOUT ANY WARRANTY; without even the implied warranty of            *
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the GNU     *
 *   Lesser General Public License for more details.                       *
 *                                                                         *
 *   You should have received a copy of the GNU Lesser General Public      *
 *   License along with this library; if not, write to the Free Software   *
 *   Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA         *
 *   02110-1301  USA                                                       *
 *                                                                         *
 *   Alternatively, this file is available under the Mozilla Public        *
 *   License Version 1.1.  You may obtain a copy of the License at         *
 *   http://www.mozilla.org/MPL/                                           *
 ***************************************************************************/

#include "tvariant.h"

#include <variant>
#include <iomanip>

#include "tstring.h"
#include "tstringlist.h"
#include "tbytevector.h"
#include "tbytevectorlist.h"
#include "fileref.h"
#include "tpropertymap.h"
#include "aifffile.h"
#include "mpegfile.h"
#include "id3v2tag.h"
#include "id3v2header.h"
#include "textidentificationframe.h"
#include "commentsframe.h"
#include "unsynchronizedlyricsframe.h"

#include <cstdlib>
#include <cctype>
#include <cstring>
#include <string>

using TagLib::ByteVector;
using TagLib::ByteVectorList;
using TagLib::List;
using TagLib::Map;
using TagLib::String;
using TagLib::StringList;
using TagLib::Variant;
using TagLib::VariantList;
using TagLib::VariantMap;

namespace {

// The number and order of the template parameters must correspond to the
// enum values in Variant::Type!
using StdVariantType = std::variant<
  std::monostate,
  bool,
  int,
  unsigned int,
  long long,
  unsigned long long,
  double,
  TagLib::String,
  TagLib::StringList,
  TagLib::ByteVector,
  TagLib::ByteVectorList,
  List<TagLib::Variant>,
  Map<TagLib::String, TagLib::Variant>
>;

template<typename T>
T getVariantValue(StdVariantType *v, bool *ok)
{
  if(const auto valPtr = std::get_if<T>(v)) {
    if(ok) {
      *ok = true;
    }
    return *valPtr;
  }
  if(ok) {
    *ok = false;
  }
  return {};
}

void printVariantToStream(std::ostream &, const StdVariantType &)
{
}

} // namespace

class Variant::VariantPrivate
{
public:
  VariantPrivate() = default;
  VariantPrivate(StdVariantType v) : data(std::move(v)) {}
  StdVariantType data;
};

////////////////////////////////////////////////////////////////////////////////
// public members
////////////////////////////////////////////////////////////////////////////////

Variant::Variant() :
  d(std::make_shared<VariantPrivate>())
{
}

Variant::Variant(int val) :
  d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(unsigned int val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(long long val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(unsigned long long val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(bool val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(double val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(const char *val) :
 d(std::make_shared<VariantPrivate>(TagLib::String(val)))
{
}

Variant::Variant(const TagLib::String &val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(const TagLib::StringList &val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(const TagLib::ByteVector &val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(const TagLib::ByteVectorList &val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(const TagLib::List<TagLib::Variant> &val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(const TagLib::Map<TagLib::String, TagLib::Variant> &val) :
 d(std::make_shared<VariantPrivate>(val))
{
}

Variant::Variant(const Variant &) = default;

////////////////////////////////////////////////////////////////////////////////

Variant::~Variant() = default;

Variant::Type Variant::type() const {
  return static_cast<Type>(d->data.index());
}

bool Variant::isEmpty() const
{
  return type() == Void;
}

template<typename T>
T Variant::value(bool *ok) const
{
  return getVariantValue<T>(&d->data, ok);
}

template bool Variant::value(bool *ok) const;
template int Variant::value(bool *ok) const;
template unsigned int Variant::value(bool *ok) const;
template long long Variant::value(bool *ok) const;
template unsigned long long Variant::value(bool *ok) const;
template double Variant::value(bool *ok) const;
template String Variant::value(bool *ok) const;
template StringList Variant::value(bool *ok) const;
template ByteVector Variant::value(bool *ok) const;
template ByteVectorList Variant::value(bool *ok) const;
template VariantList Variant::value(bool *ok) const;
template VariantMap Variant::value(bool *ok) const;

bool Variant::toBool(bool *ok) const
{
  return value<bool>(ok);
}

int Variant::toInt(bool *ok) const
{
  return value<int>(ok);
}

unsigned int Variant::toUInt(bool *ok) const
{
  return value<unsigned int>(ok);
}

long long Variant::toLongLong(bool *ok) const
{
  return value<long long>(ok);
}

unsigned long long Variant::toULongLong(bool *ok) const
{
  return value<unsigned long long>(ok);
}

double Variant::toDouble(bool *ok) const
{
  return value<double>(ok);
}

TagLib::String Variant::toString(bool *ok) const
{
  return value<TagLib::String>(ok);
}

TagLib::StringList Variant::toStringList(bool *ok) const
{
  return value<TagLib::StringList>(ok);
}

TagLib::ByteVector Variant::toByteVector(bool *ok) const
{
  return value<TagLib::ByteVector>(ok);
}

TagLib::ByteVectorList Variant::toByteVectorList(bool *ok) const
{
  return value<TagLib::ByteVectorList>(ok);
}

TagLib::List<TagLib::Variant> Variant::toList(bool *ok) const
{
  return value<TagLib::List<TagLib::Variant>>(ok);
}

TagLib::Map<TagLib::String, TagLib::Variant> Variant::toMap(bool *ok) const
{
  return value<TagLib::Map<TagLib::String, TagLib::Variant>>(ok);
}

bool Variant::operator==(const Variant &v) const
{
  return d == v.d || d->data == v.d->data;
}

bool Variant::operator!=(const Variant &v) const
{
  return !(*this == v);
}

Variant &Variant::operator=(const Variant &) = default;

////////////////////////////////////////////////////////////////////////////////
// related non-member functions
////////////////////////////////////////////////////////////////////////////////

std::ostream &operator<<(std::ostream &s, const TagLib::Variant &v)
{
  printVariantToStream(s, v.d->data);
  return s;
}

extern "C" {

struct TTTagLibTags {
  char *title;
  char *artist;
  char *album;
  char *albumArtist;
  char *genre;
  char *year;
  char *trackNumber;
  char *discNumber;
  char *composer;
  char *bpm;
  char *comment;
  char *conductor;
  char *lyricist;
  char *remixer;
  char *grouping;
  char *copyright;
  char *encodedBy;
  char *encoderSettings;
  char *fileOwner;
  char *publisher;
  char *subtitle;
  char *initialKey;
  char *lyrics;
  char *iTunesGrouping;
  char *movementName;
  char *movementIndex;
  char *movementCount;
  char *podcastCategory;
  char *podcastDescription;
  char *podcastID;
  char *podcastKeywords;
  char *originalFilename;
  unsigned char *artworkData;
  int artworkSize;
};

static char *ttDuplicate(const char *value) {
  if(value == nullptr) { return nullptr; }
  const size_t length = std::strlen(value);
  char *copy = static_cast<char *>(std::malloc(length + 1));
  if(copy == nullptr) { return nullptr; }
  std::memcpy(copy, value, length + 1);
  return copy;
}

static char *ttDuplicateString(const TagLib::String &value) {
  if(value.isEmpty()) { return nullptr; }
  return ttDuplicate(value.toCString(true));
}

static void ttSetError(char **error, const char *message) {
  if(error != nullptr) { *error = ttDuplicate(message); }
}

static TagLib::String ttString(const char *value) {
  return TagLib::String(value == nullptr ? "" : value, TagLib::String::UTF8);
}

static char *ttProperty(const TagLib::PropertyMap &properties, const char *key) {
  const TagLib::StringList values = properties.value(ttString(key));
  if(values.isEmpty()) { return nullptr; }
  return ttDuplicateString(values.front());
}

static char *ttPropertyWithFallback(const TagLib::PropertyMap &properties, const char *primaryKey, const char *fallbackKey) {
  char *value = ttProperty(properties, primaryKey);
  if(value != nullptr) { return value; }
  return ttProperty(properties, fallbackKey);
}

static char *ttID3TextFrame(TagLib::ID3v2::Tag *tag, const char *frameID) {
  if(tag == nullptr) { return nullptr; }

  const TagLib::ID3v2::FrameList frames = tag->frameList(TagLib::ByteVector(frameID));
  if(frames.isEmpty()) { return nullptr; }

  return ttDuplicateString(frames.front()->toString());
}

// Returns the file's ID3v2 tag when it is an MP3 or AIFF file that already has one.
static TagLib::ID3v2::Tag *ttExistingID3v2Tag(TagLib::File *file) {
  if(auto *mpeg = dynamic_cast<TagLib::MPEG::File *>(file)) {
    return mpeg->hasID3v2Tag() ? mpeg->ID3v2Tag() : nullptr;
  }
  if(auto *aiff = dynamic_cast<TagLib::RIFF::AIFF::File *>(file)) {
    return aiff->hasID3v2Tag() ? aiff->tag() : nullptr;
  }
  return nullptr;
}

static bool ttIsEnglish(const TagLib::ByteVector &language) {
  return language == "eng" || language == "ENG";
}

// The COMM/USLT frame TrackTag edits: language "eng" with an empty description.
// Frames in other languages or with a description (iTunNORM, Serato, ...) are not ours.
extern "C++" {
template <typename FrameType>
static FrameType *ttEnglishFrame(TagLib::ID3v2::Tag *tag, const char *frameID) {
  for(auto *frame : tag->frameList(TagLib::ByteVector(frameID))) {
    auto *typed = dynamic_cast<FrameType *>(frame);
    if(typed != nullptr && ttIsEnglish(typed->language()) && typed->description().isEmpty()) {
      return typed;
    }
  }
  return nullptr;
}

template <typename FrameType>
static char *ttEnglishFrameText(TagLib::ID3v2::Tag *tag, const char *frameID) {
  FrameType *frame = ttEnglishFrame<FrameType>(tag, frameID);
  return frame == nullptr ? nullptr : ttDuplicateString(frame->text());
}
} // extern "C++"

static void ttReplaceProperty(TagLib::PropertyMap &properties, const char *key, const char *value) {
  const TagLib::String tagKey = ttString(key);
  if(value != nullptr && value[0] != '\0') {
    properties.replace(tagKey, TagLib::StringList(ttString(value)));
  }
  else {
    properties.erase(tagKey);
  }
}

static std::string ttTrimmed(const std::string &text) {
  const size_t first = text.find_first_not_of(" \t");
  if(first == std::string::npos) { return std::string(); }
  const size_t last = text.find_last_not_of(" \t");
  return text.substr(first, last - first + 1);
}

// Vorbis comments keep the number and its total in separate fields (TRACKNUMBER +
// TRACKTOTAL, DISCNUMBER + DISCTOTAL), while the app edits them as one "n" or "n/N"
// value, as ID3's TRCK/TPOS do. The typed value replaces both fields, so every format
// stores the same thing:
//   ""    -> removes the number and the total
//   "n"   -> number = n, total removed
//   "n/N" -> number = n, total = N
// An alias total key (TOTALTRACKS/TOTALDISCS) the file already has is kept in step with
// the main one, or removed with it, so the two can never disagree.
static void ttReplaceVorbisNumberPair(TagLib::PropertyMap &properties, const char *value,
                                      const char *numberKey, const char *totalKey, const char *aliasTotalKey) {
  const std::string text = value == nullptr ? std::string() : std::string(value);
  const size_t slash = text.find('/');
  const std::string number = ttTrimmed(slash == std::string::npos ? text : text.substr(0, slash));
  const std::string total = slash == std::string::npos ? std::string() : ttTrimmed(text.substr(slash + 1));

  ttReplaceProperty(properties, numberKey, number.c_str());
  ttReplaceProperty(properties, totalKey, total.c_str());
  if(properties.contains(ttString(aliasTotalKey))) { ttReplaceProperty(properties, aliasTotalKey, total.c_str()); }
}

// Shows "n/N" when a Vorbis file stores the total separately.
static char *ttVorbisNumberPair(const TagLib::PropertyMap &properties,
                                const char *numberKey, const char *totalKey, const char *aliasTotalKey) {
  char *number = ttProperty(properties, numberKey);
  if(number == nullptr || std::strchr(number, '/') != nullptr) { return number; }

  char *total = ttPropertyWithFallback(properties, totalKey, aliasTotalKey);
  if(total == nullptr) { return number; }

  const std::string combined = std::string(number) + "/" + total;
  std::free(number);
  std::free(total);
  return ttDuplicate(combined.c_str());
}

static void ttSetID3TextFrame(TagLib::ID3v2::Tag *tag, const char *frameID, const char *value) {
  const TagLib::ByteVector id(frameID);
  const bool hasValue = value != nullptr && value[0] != '\0';
  const TagLib::ID3v2::FrameList existing = tag->frameList(id);

  // Leave the frame byte-for-byte alone when its text did not change.
  if(hasValue && existing.size() == 1 && existing.front()->toString() == ttString(value)) { return; }

  tag->removeFrames(id);
  if(!hasValue) { return; }

  auto *frame = new TagLib::ID3v2::TextIdentificationFrame(id, TagLib::String::UTF8);
  frame->setText(ttString(value));
  tag->addFrame(frame);
}

// Replaces only the "eng" frame with an empty description; other languages and
// described frames are kept as they are.
extern "C++" {
template <typename FrameType>
static void ttSetID3EnglishFrame(TagLib::ID3v2::Tag *tag, const char *frameID, const char *value) {
  const bool hasValue = value != nullptr && value[0] != '\0';
  FrameType *current = ttEnglishFrame<FrameType>(tag, frameID);
  if(hasValue && current != nullptr && current->text() == ttString(value)) { return; }

  while(current != nullptr) {
    tag->removeFrame(current, true);
    current = ttEnglishFrame<FrameType>(tag, frameID);
  }
  if(!hasValue) { return; }

  auto *frame = new FrameType(TagLib::String::UTF8);
  frame->setLanguage(TagLib::ByteVector("eng"));
  frame->setDescription(TagLib::String("", TagLib::String::UTF8));
  frame->setText(ttString(value));
  tag->addFrame(frame);
}
} // extern "C++"

// TDRC is the only ID3v2.4 date frame. Files tagged by other tools can still carry
// ID3v2.3 date frames (TYER/TDAT/TIME/TRDA) inside a v2.4 tag, where TagLib keeps
// them as separate frames and maps them to DATE too. Remove them, so a stale one
// can never be read back instead of the date the user set.
static void ttSetID3DateFrame(TagLib::ID3v2::Tag *tag, const char *value) {
  for(const char *legacyID : {"TYER", "TDAT", "TIME", "TRDA"}) {
    tag->removeFrames(TagLib::ByteVector(legacyID));
  }
  ttSetID3TextFrame(tag, "TDRC", value);
}

static void ttSetID3CommentFrame(TagLib::ID3v2::Tag *tag, const char *value) {
  ttSetID3EnglishFrame<TagLib::ID3v2::CommentsFrame>(tag, "COMM", value);
}

static void ttSetID3LyricsFrame(TagLib::ID3v2::Tag *tag, const char *value) {
  ttSetID3EnglishFrame<TagLib::ID3v2::UnsynchronizedLyricsFrame>(tag, "USLT", value);
}

// Writes every field TrackTag models as an individual ID3v2 frame. Frames TrackTag
// does not model (TXXX, POPM, GEOB, PRIV, APIC, CHAP, ...) are never touched.
static void ttApplyID3Frames(TagLib::ID3v2::Tag *tag, const TTTagLibTags *tags) {
  ttSetID3TextFrame(tag, "TIT2", tags->title);
  ttSetID3TextFrame(tag, "TPE1", tags->artist);
  ttSetID3TextFrame(tag, "TALB", tags->album);
  ttSetID3TextFrame(tag, "TPE2", tags->albumArtist);
  ttSetID3TextFrame(tag, "TCON", tags->genre);
  ttSetID3DateFrame(tag, tags->year);
  ttSetID3TextFrame(tag, "TRCK", tags->trackNumber);
  ttSetID3TextFrame(tag, "TPOS", tags->discNumber);
  ttSetID3TextFrame(tag, "TCOM", tags->composer);
  ttSetID3TextFrame(tag, "TBPM", tags->bpm);
  ttSetID3CommentFrame(tag, tags->comment);
  ttSetID3LyricsFrame(tag, tags->lyrics);
  ttSetID3TextFrame(tag, "TPE3", tags->conductor);
  ttSetID3TextFrame(tag, "TEXT", tags->lyricist);
  ttSetID3TextFrame(tag, "TPE4", tags->remixer);
  ttSetID3TextFrame(tag, "TIT1", tags->grouping);
  ttSetID3TextFrame(tag, "TCOP", tags->copyright);
  ttSetID3TextFrame(tag, "TENC", tags->encodedBy);
  ttSetID3TextFrame(tag, "TSSE", tags->encoderSettings);
  ttSetID3TextFrame(tag, "TOWN", tags->fileOwner);
  ttSetID3TextFrame(tag, "TPUB", tags->publisher);
  ttSetID3TextFrame(tag, "TIT3", tags->subtitle);
  ttSetID3TextFrame(tag, "TKEY", tags->initialKey);
  ttSetID3TextFrame(tag, "GRP1", tags->iTunesGrouping);
  ttSetID3TextFrame(tag, "MVNM", tags->movementName);
  ttSetID3TextFrame(tag, "MVIN", tags->movementIndex);
  ttSetID3TextFrame(tag, "MVCN", tags->movementCount);
  ttSetID3TextFrame(tag, "TCAT", tags->podcastCategory);
  ttSetID3TextFrame(tag, "TDES", tags->podcastDescription);
  ttSetID3TextFrame(tag, "TGID", tags->podcastID);
  ttSetID3TextFrame(tag, "TKWD", tags->podcastKeywords);
  ttSetID3TextFrame(tag, "TOFN", tags->originalFilename);

}

static int ttWriteAIFFTags(const char *path, const TTTagLibTags *tags, char **error) {
  TagLib::RIFF::AIFF::File file(path, false);
  if(!file.isValid()) { ttSetError(error, "TagLib could not open the AIFF file."); return 0; }

  TagLib::ID3v2::Tag *tag = file.tag();
  if(tag == nullptr) { ttSetError(error, "TagLib could not create an AIFF ID3 tag."); return 0; }

  ttApplyID3Frames(tag, tags);

  if(!file.save(TagLib::ID3v2::v4)) { ttSetError(error, "TagLib failed to save AIFF metadata."); return 0; }
  return 1;
}

// Keeps the file's ID3v2 version (v2.2 can only be rendered as v2.3). Files without
// an ID3v2 tag get v2.3, as TrackTag wrote before.
static TagLib::ID3v2::Version ttMPEGSaveVersion(TagLib::MPEG::File &file) {
  if(!file.hasID3v2Tag()) { return TagLib::ID3v2::v3; }
  return file.ID3v2Tag()->header()->majorVersion() >= 4 ? TagLib::ID3v2::v4 : TagLib::ID3v2::v3;
}

static int ttWriteMPEGTags(const char *path, const TTTagLibTags *tags, char **error) {
  TagLib::MPEG::File file(path, false);
  if(!file.isValid()) { ttSetError(error, "TagLib could not open the MP3 file."); return 0; }

  const TagLib::ID3v2::Version version = ttMPEGSaveVersion(file);
  TagLib::ID3v2::Tag *tag = file.ID3v2Tag(true);
  if(tag == nullptr) { ttSetError(error, "TagLib could not create an MP3 ID3 tag."); return 0; }

  ttApplyID3Frames(tag, tags);

  // StripNone + DoNotDuplicate: existing ID3v1/APE tags are written back unchanged and
  // missing ones are not created.
  if(!file.save(TagLib::MPEG::File::AllTags, TagLib::File::StripNone, version, TagLib::File::DoNotDuplicate)) {
    ttSetError(error, "TagLib failed to save MP3 metadata.");
    return 0;
  }
  return 1;
}

static bool ttHasExtension(const char *path, const char *extension) {
  if(path == nullptr || extension == nullptr) { return false; }

  const char *dot = std::strrchr(path, '.');
  if(dot == nullptr) { return false; }
  ++dot;

  while(*dot != '\0' && *extension != '\0') {
    const unsigned char lhs = static_cast<unsigned char>(*dot);
    const unsigned char rhs = static_cast<unsigned char>(*extension);
    if(std::tolower(lhs) != std::tolower(rhs)) { return false; }
    ++dot;
    ++extension;
  }
  return *dot == '\0' && *extension == '\0';
}

static const char *ttMimeType(const unsigned char *data, int size) {
  if(data == nullptr || size < 4) { return nullptr; }
  if(size >= 3 && data[0] == 0xFF && data[1] == 0xD8 && data[2] == 0xFF) { return "image/jpeg"; }
  if(size >= 4 && data[0] == 0x89 && data[1] == 0x50 && data[2] == 0x4E && data[3] == 0x47) { return "image/png"; }
  return nullptr;
}

static int ttCopyArtwork(TagLib::FileRef &fileRef, TTTagLibTags *tags) {
  TagLib::List<TagLib::VariantMap> pictures = fileRef.complexProperties(ttString("PICTURE"));
  if(pictures.isEmpty()) { return 1; }

  for(auto it = pictures.begin(); it != pictures.end(); ++it) {
    TagLib::VariantMap picture = *it;
    TagLib::Variant dataVariant = picture.value(ttString("data"));
    bool ok = false;
    TagLib::ByteVector data = dataVariant.toByteVector(&ok);
    if(!ok || data.isEmpty()) { continue; }

    tags->artworkSize = static_cast<int>(data.size());
    tags->artworkData = static_cast<unsigned char *>(std::malloc(tags->artworkSize));
    if(tags->artworkData == nullptr) { return 0; }
    std::memcpy(tags->artworkData, data.data(), tags->artworkSize);
    return 1;
  }
  return 1;
}

int TTTagLibRead(const char *path, TTTagLibTags *tags, char **error) {
  if(tags == nullptr) { ttSetError(error, "Invalid tag output."); return 0; }
  std::memset(tags, 0, sizeof(TTTagLibTags));

  TagLib::FileRef fileRef(path, true);
  if(fileRef.isNull()) { ttSetError(error, "TagLib could not open the file."); return 0; }

  TagLib::PropertyMap properties = fileRef.properties();
  tags->title = ttProperty(properties, "TITLE");
  tags->artist = ttProperty(properties, "ARTIST");
  tags->album = ttProperty(properties, "ALBUM");
  tags->albumArtist = ttProperty(properties, "ALBUMARTIST");
  tags->genre = ttProperty(properties, "GENRE");
  const bool isID3File = dynamic_cast<TagLib::MPEG::File *>(fileRef.file()) != nullptr
    || dynamic_cast<TagLib::RIFF::AIFF::File *>(fileRef.file()) != nullptr;
  tags->year = ttProperty(properties, "DATE");
  tags->trackNumber = isID3File ? ttProperty(properties, "TRACKNUMBER")
                                : ttVorbisNumberPair(properties, "TRACKNUMBER", "TRACKTOTAL", "TOTALTRACKS");
  tags->discNumber = isID3File ? ttProperty(properties, "DISCNUMBER")
                               : ttVorbisNumberPair(properties, "DISCNUMBER", "DISCTOTAL", "TOTALDISCS");
  tags->composer = ttProperty(properties, "COMPOSER");
  tags->bpm = ttProperty(properties, "BPM");
  tags->comment = ttProperty(properties, "COMMENT");
  tags->conductor = ttProperty(properties, "CONDUCTOR");
  tags->lyricist = ttProperty(properties, "LYRICIST");
  tags->remixer = ttProperty(properties, "REMIXER");
  tags->grouping = ttPropertyWithFallback(properties, "WORK", "GROUPING");
  tags->copyright = ttProperty(properties, "COPYRIGHT");
  tags->encodedBy = ttProperty(properties, "ENCODEDBY");
  tags->encoderSettings = ttProperty(properties, "ENCODING");
  tags->fileOwner = ttPropertyWithFallback(properties, "OWNER", "FILEOWNER");
  tags->publisher = ttProperty(properties, "LABEL");
  tags->subtitle = ttProperty(properties, "SUBTITLE");
  tags->initialKey = ttPropertyWithFallback(properties, "INITIALKEY", "KEY");
  tags->lyrics = ttProperty(properties, "LYRICS");
  tags->iTunesGrouping = ttProperty(properties, "GROUPING");
  tags->movementName = ttProperty(properties, "MOVEMENTNAME");
  tags->movementIndex = ttPropertyWithFallback(properties, "MOVEMENTNUMBER", "MOVEMENTINDEX");
  tags->movementCount = ttPropertyWithFallback(properties, "MOVEMENTCOUNT", "MOVEMENTTOTAL");
  if(tags->movementCount == nullptr) { tags->movementCount = ttProperty(properties, "TOTALMOVEMENTS"); }
  tags->podcastCategory = ttProperty(properties, "PODCASTCATEGORY");
  tags->podcastDescription = ttPropertyWithFallback(properties, "PODCASTDESCRIPTION", "PODCASTDESC");
  tags->podcastID = ttProperty(properties, "PODCASTID");
  tags->podcastKeywords = ttPropertyWithFallback(properties, "PODCASTKEYWORDS", "KEYWORDS");
  if(TagLib::ID3v2::Tag *id3 = ttExistingID3v2Tag(fileRef.file())) {
    // Read the same frames ttApplyID3Frames writes, so saving never copies
    // values between frames (e.g. GRP1 into TIT1, or a German COMM into "eng").
    // DATE lists every date frame in frame order, so a stray v2.3 TYER placed before
    // TDRC would win. TDRC is the frame ttApplyID3Frames writes; v2.2/v2.3 tags have
    // their TYER(+TDAT) folded into TDRC by TagLib while parsing.
    if(char *recordingDate = ttID3TextFrame(id3, "TDRC")) {
      std::free(tags->year);
      tags->year = recordingDate;
    }
    std::free(tags->grouping);
    tags->grouping = ttID3TextFrame(id3, "TIT1");
    std::free(tags->comment);
    tags->comment = ttEnglishFrameText<TagLib::ID3v2::CommentsFrame>(id3, "COMM");
    std::free(tags->lyrics);
    tags->lyrics = ttEnglishFrameText<TagLib::ID3v2::UnsynchronizedLyricsFrame>(id3, "USLT");
    if(tags->fileOwner == nullptr) { tags->fileOwner = ttID3TextFrame(id3, "TOWN"); }
    if(tags->initialKey == nullptr) { tags->initialKey = ttID3TextFrame(id3, "TKEY"); }
    if(tags->movementCount == nullptr) { tags->movementCount = ttID3TextFrame(id3, "MVCN"); }
    if(tags->podcastDescription == nullptr) { tags->podcastDescription = ttID3TextFrame(id3, "TDES"); }
    if(tags->podcastKeywords == nullptr) { tags->podcastKeywords = ttID3TextFrame(id3, "TKWD"); }
  }
  tags->originalFilename = ttProperty(properties, "ORIGINALFILENAME");

  if(!ttCopyArtwork(fileRef, tags)) { ttSetError(error, "Failed to copy artwork data."); return 0; }
  return 1;
}

int TTTagLibWrite(const char *path, const TTTagLibTags *tags, char **error) {
  if(tags == nullptr) { ttSetError(error, "Invalid tag input."); return 0; }
  if(ttHasExtension(path, "aiff") || ttHasExtension(path, "aif")) {
    return ttWriteAIFFTags(path, tags, error);
  }
  if(ttHasExtension(path, "mp3")) {
    return ttWriteMPEGTags(path, tags, error);
  }

  TagLib::FileRef fileRef(path, true);
  if(fileRef.isNull()) { ttSetError(error, "TagLib could not open the file."); return 0; }

  TagLib::PropertyMap properties = fileRef.properties();
  ttReplaceProperty(properties, "TITLE", tags->title);
  ttReplaceProperty(properties, "ARTIST", tags->artist);
  ttReplaceProperty(properties, "ALBUM", tags->album);
  ttReplaceProperty(properties, "ALBUMARTIST", tags->albumArtist);
  ttReplaceProperty(properties, "GENRE", tags->genre);
  ttReplaceProperty(properties, "DATE", tags->year);
  ttReplaceVorbisNumberPair(properties, tags->trackNumber, "TRACKNUMBER", "TRACKTOTAL", "TOTALTRACKS");
  ttReplaceVorbisNumberPair(properties, tags->discNumber, "DISCNUMBER", "DISCTOTAL", "TOTALDISCS");
  ttReplaceProperty(properties, "COMPOSER", tags->composer);
  ttReplaceProperty(properties, "BPM", tags->bpm);
  ttReplaceProperty(properties, "COMMENT", tags->comment);
  ttReplaceProperty(properties, "CONDUCTOR", tags->conductor);
  ttReplaceProperty(properties, "LYRICIST", tags->lyricist);
  ttReplaceProperty(properties, "REMIXER", tags->remixer);
  ttReplaceProperty(properties, "WORK", tags->grouping);
  ttReplaceProperty(properties, "COPYRIGHT", tags->copyright);
  ttReplaceProperty(properties, "ENCODEDBY", tags->encodedBy);
  ttReplaceProperty(properties, "ENCODING", tags->encoderSettings);
  ttReplaceProperty(properties, "OWNER", tags->fileOwner);
  ttReplaceProperty(properties, "FILEOWNER", tags->fileOwner);
  ttReplaceProperty(properties, "LABEL", tags->publisher);
  ttReplaceProperty(properties, "SUBTITLE", tags->subtitle);
  ttReplaceProperty(properties, "INITIALKEY", tags->initialKey);
  ttReplaceProperty(properties, "KEY", tags->initialKey);
  ttReplaceProperty(properties, "LYRICS", tags->lyrics);
  ttReplaceProperty(properties, "GROUPING", tags->iTunesGrouping);
  ttReplaceProperty(properties, "MOVEMENTNAME", tags->movementName);
  ttReplaceProperty(properties, "MOVEMENTNUMBER", tags->movementIndex);
  ttReplaceProperty(properties, "MOVEMENTINDEX", tags->movementIndex);
  ttReplaceProperty(properties, "MOVEMENTCOUNT", tags->movementCount);
  ttReplaceProperty(properties, "MOVEMENTTOTAL", tags->movementCount);
  ttReplaceProperty(properties, "TOTALMOVEMENTS", tags->movementCount);
  ttReplaceProperty(properties, "PODCASTCATEGORY", tags->podcastCategory);
  ttReplaceProperty(properties, "PODCASTDESCRIPTION", tags->podcastDescription);
  properties.erase(ttString("PODCASTDESC"));
  ttReplaceProperty(properties, "PODCASTID", tags->podcastID);
  ttReplaceProperty(properties, "PODCASTKEYWORDS", tags->podcastKeywords);
  ttReplaceProperty(properties, "KEYWORDS", tags->podcastKeywords);
  ttReplaceProperty(properties, "ORIGINALFILENAME", tags->originalFilename);
  fileRef.setProperties(properties);

  if(!fileRef.save()) { ttSetError(error, "TagLib failed to save metadata."); return 0; }
  return 1;
}

int TTTagLibWriteArtwork(const char *path, const unsigned char *data, int size, char **error) {
  const char *mimeType = ttMimeType(data, size);
  if(mimeType == nullptr) { ttSetError(error, "Unsupported artwork format."); return 0; }

  TagLib::FileRef fileRef(path, true);
  if(fileRef.isNull()) { ttSetError(error, "TagLib could not open the file."); return 0; }

  TagLib::VariantMap picture;
  picture.insert(ttString("data"), TagLib::Variant(TagLib::ByteVector(reinterpret_cast<const char *>(data), static_cast<unsigned int>(size))));
  picture.insert(ttString("mimeType"), TagLib::Variant(ttString(mimeType)));
  picture.insert(ttString("pictureType"), TagLib::Variant(ttString("Front Cover")));
  picture.insert(ttString("description"), TagLib::Variant(ttString("")));

  TagLib::List<TagLib::VariantMap> pictures;
  pictures.append(picture);
  if(!fileRef.setComplexProperties(ttString("PICTURE"), pictures)) { ttSetError(error, "TagLib failed to update artwork."); return 0; }
  if(!fileRef.save()) { ttSetError(error, "TagLib failed to save artwork."); return 0; }
  return 1;
}

int TTTagLibRemoveArtwork(const char *path, char **error) {
  TagLib::FileRef fileRef(path, true);
  if(fileRef.isNull()) { ttSetError(error, "TagLib could not open the file."); return 0; }

  TagLib::List<TagLib::VariantMap> pictures;
  if(!fileRef.setComplexProperties(ttString("PICTURE"), pictures)) { ttSetError(error, "TagLib failed to remove artwork."); return 0; }
  if(!fileRef.save()) { ttSetError(error, "TagLib failed to save artwork removal."); return 0; }
  return 1;
}

void TTTagLibFreeTags(TTTagLibTags *tags) {
  if(tags == nullptr) { return; }
  std::free(tags->title);
  std::free(tags->artist);
  std::free(tags->album);
  std::free(tags->albumArtist);
  std::free(tags->genre);
  std::free(tags->year);
  std::free(tags->trackNumber);
  std::free(tags->discNumber);
  std::free(tags->composer);
  std::free(tags->bpm);
  std::free(tags->comment);
  std::free(tags->conductor);
  std::free(tags->lyricist);
  std::free(tags->remixer);
  std::free(tags->grouping);
  std::free(tags->copyright);
  std::free(tags->encodedBy);
  std::free(tags->encoderSettings);
  std::free(tags->fileOwner);
  std::free(tags->publisher);
  std::free(tags->subtitle);
  std::free(tags->initialKey);
  std::free(tags->lyrics);
  std::free(tags->iTunesGrouping);
  std::free(tags->movementName);
  std::free(tags->movementIndex);
  std::free(tags->movementCount);
  std::free(tags->podcastCategory);
  std::free(tags->podcastDescription);
  std::free(tags->podcastID);
  std::free(tags->podcastKeywords);
  std::free(tags->originalFilename);
  std::free(tags->artworkData);
  std::memset(tags, 0, sizeof(TTTagLibTags));
}

void TTTagLibFreeString(char *string) {
  std::free(string);
}

}
