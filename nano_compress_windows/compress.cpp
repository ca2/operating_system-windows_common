//
// Created by camilo on 2025-07-11 04:42 <3ThomasBorregaardSorensen!!
//
//
// Created by camilo on 2024-05-27 02:11 <3ThomasBorregaardSorensen!!
//
#include "platform.h"
#include "compress.h"
#include "acme/filesystem/filesystem/directory_system.h"
#include "acme/_operating_system.h"
#include "folder_zip/_.h"
#include "folder_zip/folder.h"
#include "acme/filesystem/filesystem/file_system.h"
#include "acme/filesystem/filesystem/listing.h"


namespace windows_common
{
    namespace nano
    {
        namespace compress
        {
            compress::compress()
            {
            }


            compress::~compress()
            {
            }


            void compress::unzip(const ::file::path& pathFolder, const ::payload& payloadZip)
            {
                ::string operation = "initialize ZIP extraction";
                ::string currentEntry;
                try
                {
                    // Shell CopyHere is asynchronous and may display a Windows copy dialog.
                    // Extract synchronously so dependencies and launching see completed files.
                    ::pointer<::folder_zip::folder> archive;
                    construct_newø(archive);
                    operation = "open ZIP archive";
                    archive->open_for_reading(file_system()->get_reader(payloadZip));
                    ::file::listing_base entries;
                    entries.m_bRecursive = true;
                    operation = "read ZIP directory";
                    archive->enumerate(entries);
                    if (entries.is_empty())
                        throw ::exception(error_failed, "The ZIP archive contains no entries.");
                    operation = "create extraction directory";
                    directory_system()->create(pathFolder);
                    information() << "Extracting ZIP synchronously: " << payloadZip.as_file_path();
                    for (const auto& entry : entries)
                    {
                        ::string relative(entry);
                        relative.replace_with("/", "\\");
                        ::string_array_base parts;
                        parts.explode("/", relative);
                        if (relative.begins("/") || relative.contains(":") || parts.contains("..") || parts.contains("."))
                            throw ::exception(error_failed, "Unsafe ZIP entry: " + relative);
                        for (const auto& part : parts)
                        {
                            // Win32 normalizes trailing dots/spaces, including disguised '..' components.
                            if (part.ends(".") || part.ends(" "))
                                throw ::exception(error_failed, "Unsafe ZIP entry: " + relative);
                        }
                        currentEntry = relative;
                        operation = "extract ZIP entry";
                        const auto destination = pathFolder / relative;
                        if (relative.ends("/") || (entry.is_folder() && !relative.case_insensitive_ends(".zip")))
                        {
                            directory_system()->create(destination);
                            continue;
                        }
                        ::memory contents;
                        archive->extract(contents, entry);
                        if (contents.size() != entry.m_iSize)
                            throw ::exception(error_failed, "Incomplete ZIP entry: " + relative);
                        operation = "create destination directory";
                        directory_system()->create(destination.folder());
                        // Also create empty files such as operating_system_packages.txt.
                        operation = "replace destination file";
                        file_system()->put_block(destination, contents);
                        operation = "verify replaced file";
                        if (!(file_system()->as_memory(destination) == contents))
                            throw ::exception(error_failed, "The extracted file does not match the archive bytes.");
                        operation = "set extracted file timestamp";
                        file_system()->set_modification_time(destination, archive->get_modification_time());
                    }
                    information() << "ZIP extraction completed: " << entries.size() << " entries.";
                    return;
                }
                catch (const ::exception& exception)
                {
                    auto reason = exception.m_strMessage.has_character()
                        ? exception.m_strMessage : exception.get_message();
                    if ((operation == "open ZIP archive" || operation == "read ZIP directory")
                        && !exception.m_strMessage.has_character())
                        reason = "The archive is unreadable or is not a complete ZIP (it may be corrupt or truncated). " + reason;
                    ::string diagnostic = "ZIP extraction failed.\nArchive: " + payloadZip.as_file_path()
                        + "\nDestination: " + pathFolder + "\nOperation: " + operation;
                    if (currentEntry.has_character()) diagnostic += "\nFile: " + currentEntry;
                    diagnostic += "\nReason: " + reason;
                    if (exception.m_strDetails.has_character()) diagnostic += "\n" + exception.m_strDetails;
                    if (exception.estatus() == error_file_sharing_violation
                        || exception.estatus() == error_file_access_denied)
                        diagnostic += "\nClose Store and applications using this installation, then retry.";
                    error() << diagnostic;
                    throw ::exception(exception.estatus(), diagnostic);
                }
            }
        } // namespace compress
    } // namespace nano
} // namespace windows_common
