#include <unistd.h>
#include <fcntl.h>
#include <sys/types.h>

int main(int argc, char *argv[])
{
    // check the input- if there aren't exactly 2 files (and the program itself) the program will fail.
    if (argc != 3)
    {
        const char msg[] = "Usage: ./copy_my <source> <destination>\n";
        write(2, msg, sizeof(msg) - 1);
        return 1;
    }

    // can we open the file?
    const char notOpenSource[] = "Error: can't open source\n";
    int source_file = open(argv[1], O_RDONLY);
    if (source_file < 0)
    {
        write(2, notOpenSource, sizeof(notOpenSource) - 1);
        return 1;
    }

    // is the destination file exist? if it does we'll ask if can be override
    char ans = 'y'; // defenition
    const char question[] = "Destination file already exists. Copy will overwrite it. Continue? (y/n)\n";
    const char inputErr[] = "Error reading input\n";
    const char cancelCpy[] = "copy cancelled by user\n";

    int overwrite_allowed = 1; // default: if destination isn't exist no need to check
    int destExist = (access(argv[2], F_OK) == 0);
    if (destExist)
    {
        overwrite_allowed = 0; // it will change when we'll get y

        while (1)
        {
            write(1, question, sizeof(question) - 1);

            // if read fails, stdout inputErr
            if (read(0, &ans, 1) <= 0)
            {
                write(2, inputErr, sizeof(inputErr) - 1);
                close(source_file);
                return 1;
            }

            // if y-> breaks the while and goes to override
            if (ans == 'y')
            {
                overwrite_allowed = 1;
                break;
            }

            // if n-> the file is cancelled
            if (ans == 'n')
            {
                write(1, cancelCpy, sizeof(cancelCpy) - 1);
                close(source_file);
                return 0;
            }

            // everything else? ask again
            if (ans != 'y' && ans != 'n')
            {
                continue;
            }
        }
    }

    int destFlags = O_WRONLY | O_CREAT;      // Flags: O_WRONLY-> always open for writng, O_CREAT-> if doesn't exist create | -> OR for bits
    if (destExist && overwrite_allowed == 1) // if the dest file exist and user approved override, O_TRUNC-> deletes former content
    {
        destFlags |= O_TRUNC; // O_TRUNC-> overrides former content
    }

    // open file for writing
    int destFile = open(argv[2], destFlags, 0644); // argv[2]-> the file name the user has transfered at the comand line, destFlags-> contains the flags: O_WRONLY | O_CREAT | O_TRUNC, 0664-> are the permissions the dest file will get only if it's new

    if (destFile < 0) // if open fails it returns val<0
    {
        const char errorDest[] = "ERROR: can't open destination file\n";

        write(2, errorDest, sizeof(errorDest) - 1); // write the Error msg to stderr, write's first argument '2'
        close(source_file);                         // close the source file before exiting on error
        return 1;                                   // exit from file with a fail value
    }

    char buffer[4096];                                                  // for copy, not for a messages
    ssize_t bytesRead;                                                  // can be positive ir negative, mostly works with read and write; positive-> how many bytes copied, negative-> error, 0-> EOF
    while ((bytesRead = read(source_file, buffer, sizeof(buffer))) > 0) // reads 4096 byets (the num we decided) from source file
    {
        // NOTE: write() may write fewer bytes than requested (partial write).
        // Therefore, we must loop until we write *all* bytesRead bytes to the destination.
        ssize_t totalWritten = 0; // how many bytes from this buffer were already written to dest

        while (totalWritten < bytesRead)
        {
            // write the remaining bytes (bytesRead - totalWritten) starting from buffer + totalWritten
            ssize_t bytesWritten = write(destFile, buffer + totalWritten, bytesRead - totalWritten);

            // if write fails (returns negative) -> print error and exit
            if (bytesWritten < 0)
            {
                const char ErrWrite[] = "Error: writing Failed\n";
                write(2, ErrWrite, sizeof(ErrWrite) - 1);

                // close files in case of an Error
                close(destFile);
                close(source_file);
                return 1;
            }

            // advance by the amount that was successfully written
            totalWritten += bytesWritten;
        }
    }

    if (bytesRead < 0) // if it doesn't even enters the loop
    {
        const char ErrRead[] = "Error: reading Failed\n";
        write(2, ErrRead, sizeof(ErrRead) - 1);

        // close files in case of an Error
        close(destFile);
        close(source_file);
        return 1;
    }

    // close files after using
    close(destFile);
    close(source_file);
    return 0;
}
