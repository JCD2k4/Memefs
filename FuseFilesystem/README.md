
# Project 4: MEMEfs — A Custom FUSE Filesystem

<!-- TODO (1): A brief description of what this project does and who it's for! -->

## How to Build?
You've been provided a Makefile. If you need to change something, please document it here. Otherwise read the following instructions.

The following will run you through how to compile and fuse setup:

<!-- NOTE: below is how you represent a code block in markdown! -->
```bash
# Step 1: Compile mkmemefs

make build_mkmemefs

# Step 2: Run mkmemefs to create an memefs image

./mkmemefs <image_filename> <volume-name>

# Step 3: Create Test Dir (under /tmp). Note that this dir only needs to be created once. DO NOT PULL FILES IN THIS DIR (IT NEEDS TO REMAIN EMPTY). YOU'VE BEEN WARNED. 

make create_dir

# Step 4: Mount the Filesystem
./memefs <image_filename> <mount-point>

#Optional: Clean unmount
make unmount_memefs

```


# Explain the Build Process
<!-- TODO (3): Complete this.  -->

# Explain Memefs Source Code
<!-- TODO (4): Complete this.  -->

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
Also everything from the project instructions
<!-- You're encouraged to add references. Above is the Markdown.md method to add references -->


## Authors
<!-- You should always credit yourself in readme's of projects you work on -->
- [@JCD2k4](https://github.com/UMBC-CMSC421/project4-JCD2k4)