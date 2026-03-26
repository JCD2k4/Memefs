
# Project 4: MEMEfs — A Custom FUSE Filesystem

<!-- TODO (1): A brief description of what this project does and who it's for! -->

## How to Build?
You've been provided a Makefile. If you need to change something, please document it here. Otherwise read the following instructions.

The following will run you through how to compile and fuse setup:

<!-- NOTE: below is how you represent a code block in markdown! -->
```bash
# Step 1: Compile mkmemefs and memefs

make build

# Step 2: Run mkmemefs to create an memefs image

make create_memefs_image

# Step 3: Create Test Dir (under /tmp). Note that this dir only needs to be created once. DO NOT PULL FILES IN THIS DIR (IT NEEDS TO REMAIN EMPTY). YOU'VE BEEN WARNED. 

make create_dir

# Step 4: Mount the Filesystem
make mount_memefs

#Optional: Clean unmount
make unmount_memefs

```


# Explain the Build Process
When building, the instructions above:
- Compiles mkmemefs.c and memefs.c
- Creates an image file
- creates the memefs directory under /tmp
- Mounts the file system

# Explain Memefs Source Code
Here are the functions
- main: parses image and mount-dir argument and opens the image; Converts the FAT into host byte order
- load_superblock: Seeks to block 255, reads the 512-byte superblock, converts all fields to host byte order, and checks the ```"?MEMEFS++CMSC421"``` signature
- load_directory: Reads the 14 single directory blocks, converts fields to host byte order, and sets the directory count
- get_offset: A helper I made; returns a byte offset in the image where the entry lives
- memefs_getattr: Gets the attributes for a file and is used for ```STAT```
- memefs_readdir: Puts ```.```, ```..```, and any other nonempty directory to FUSE's ```filler```, allowing ls to be used
- memefs_open: Makes sure that the path exists in dir_entries[] and saves the entry index ```fi->fh``` so subsequent calls don't have to re-search
- memefs_read: Looks through the FAT chain, and copies up to ```size``` bytes starting at file offset into the buffer
- memefs_create: Creates a brand new file (callback during echo). It finds a free directory slot and a free data block, writes it to disk, and updates both FATs
- memefs_write: Handles writes and appends; Copues data into blocks and if the size grows, it updates ```dir_entry->size```, rewrites the on-disk entry, and flushes both FATs. That last step was added during debugging, it might not be necessary.
- memefs_unlink: Deletes a file by fiinding its directory entry, frees all FAT blocks in the chain, updates both FAT copies, and clears memory
- memefs_truncate: Enlarges and shrinks files. Enlarge-Allocate extra free blocks; Shrinks- Finds the last block and frees everything after it



# References
[IBM: l-fuse](https://developer.ibm.com/articles/l-fuse/)  
[Fuse Video tutorial](https://www.youtube.com/watch?v=LZCILvr5tUk)  
[Fuse Article tutorial](https://www.maastaar.net/fuse/linux/filesystem/c/2016/05/21/writing-a-simple-filesystem-using-fuse/)  
[Fuse Header](https://libfuse.github.io/doxygen/fuse_8h_source.html)  
[Fuse Example](https://github.com/libfuse/libfuse/blob/master/example/hello.c)  
[File types](https://www.gnu.org/software/libc/manual/html_node/Testing-File-Type.html#Testing-File-Type)  
[Why n-link is 2](https://unix.stackexchange.com/questions/101515/why-does-a-new-directory-have-a-hard-link-count-of-2-before-anything-is-added-to/101536#101536)  
[Pread](https://www.ibm.com/docs/en/zos/2.4.0?topic=lf-pread-read-from-file-socket-without-file-pointer-change)  
[File descriptors](https://stackoverflow.com/questions/5256599/what-are-file-descriptors-explained-in-simple-terms)  
[Seek Set](https://stackoverflow.com/questions/56433377/why-is-the-beginning-of-a-c-file-stream-called-seek-set)  
[Why do we use ntohs](https://linux.die.net/man/3/ntohs)  
[Lseek](https://www.geeksforgeeks.org/lseek-in-c-to-read-the-alternate-nth-byte-and-write-it-in-another-file/)  
[HMC Explanation](https://www.cs.hmc.edu/~geoff/classes/hmc.cs137.202001/homework/fuse/fuse_doc.html)  
[Libfuse Struct Reference](https://libfuse.github.io/doxygen/structfuse__operations.html)
[Sys/stat.h](https://pubs.opengroup.org/onlinepubs/7908799/xsh/sysstat.h.html)
[Corrupted Loose Object Fixes](https://stackoverflow.com/questions/4254389/git-corrupt-loose-object)  
[Github example](https://github.com/libfuse/libfuse/blob/master/example/hello_ll.c)
Also everything from the project  
Also Chat Generative Pretrained Transformers for debugging
<!-- You're encouraged to add references. Above is the Markdown.md method to add references -->


## Authors
<!-- You should always credit yourself in readme's of projects you work on -->
- [@JCD2k4](https://github.com/UMBC-CMSC421/project4-JCD2k4)
