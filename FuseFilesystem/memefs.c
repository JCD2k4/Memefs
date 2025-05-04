#define FUSE_USE_VERSION 35
#include <fuse3/fuse.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>

int memefs_getattr(const char *, struct stat *, struct fuse_file_info *fi); //Retrieves file attributes, the metadata (permissions, size, timestamps).
int memefs_readdir(const char *, void *, fuse_fill_dir_t, off_t, struct fuse_file_info *); //List directory contents
int memefs_open(const char *, struct fuse_file_info *); //Validate file existence and open it.
int memefs_read(const char *path, char *buf, size_t size, off_t off, struct fuse_file_info *fi); //Read data from an open file descriptor.



static void fill_superblock(const char *volname);

char* image_file;
char* mount_point;
int size;
int offset = 0;
typedef struct memefs_superblock
{
    char signature[16];        // Filesystem signature
    uint8_t cleanly_unmounted; // Flag for unmounted state
    uint8_t reseerved1[3];     // Reserved bytes
    uint32_t fs_version;       // Filesystem version
    uint8_t fs_ctime[8];       // Creation timestamp in BCD format
    uint16_t main_fat;         // Starting block for main FAT
    uint16_t main_fat_size;    // Size of the main FAT
    uint16_t backup_fat;       // Starting block for backup FAT
    uint16_t backup_fat_size;  // Size of the backup FAT
    uint16_t directory_start;  // Starting block for directory
    uint16_t directory_size;   // Directory size in blocks
    uint16_t num_user_blocks;  // Number of user data blocks
    uint16_t first_user_block; // First user data block
    char volume_label[16];     // Volume label
    uint8_t unused[448];       // Unused space for alignment
} __attribute__((packed)) memefs_superblock_t;

static struct fuse_operations ops = {
    .getattr = memefs_getattr,
    .readdir = memefs_readdir,
    .open = memefs_open,
    .read = memefs_read,
};

static struct stat regular_file = {
    .st_mode = S_IFREG | 00400, // Regular file with read/write permissions for owner and read for others.
};

int main(int argc, char*argv[]){

    if (argc != 3) {
        printf("Incorrect number of arguments\n");
        return 1;
    }

    image_file = argv[1];
    mount_point = argv[2];

    return fuse_main(argc - 1, &argv[1], &ops, NULL);
    

}


//int fuse_fs_getattr(struct fuse_fs *fs, const char *path, struct stat *buf,struct fuse_file_info *fi);
int memefs_getattr(const char *path, struct stat *buf, struct fuse_file_info *fi){
    //This function retrieves file attributes, the metadata (permissions, size, timestamps).

    memset(buf, 0, sizeof(struct stat));
    if (strcmp(path, "/") == 0) {
        // If the path is the root directory, set its attributes.
        buf->st_mode = S_IFDIR | 00400; // Directory with read/write/execute permissions for owner and read/execute for others.
        buf->st_nlink = 2;
        return 0;
    }

    if (strcmp(path, "/my_file") == 0) {
        // If the path is a specific file, set its attributes.
        buf->st_mode = S_IFREG | 0644;; // Regular file with read/write permissions for owner and read for others.
        buf->st_nlink = 1;
        buf->st_size = strlen("Hello World\n"); // Set the file size.
        return 0;
    }

    return -ENOENT;
}

int memefs_readdir(const char *path, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi){
    //This function lists the contents of a directory.
    //It populates the buffer with the names of files and directories within the specified path.
    
    if (strcmp(path, "/") == 0) {
        // If the path is the root directory, add its contents to the buffer.
        filler(buf, "my_file", &regular_file, 0, 0);
    }
    return 0;
}
int memefs_open(const char *path, struct fuse_file_info *fi){
    //This function validates the file existence and opens it.
    //It checks if the file exists in the filesystem and prepares it for reading or writing.

   if (strcmp(path, "/my_file") == 0) {
        
        return 0;
    }
    return -ENOENT; // Return an error if the file does not exist.
}

int memefs_read(const char *path, char *buf, size_t size, off_t off, struct fuse_file_info *fi){
    //This function reads data from an open file descriptor.
    //It retrieves the requested amount of data from the specified file and copies it into the provided buffer.

    if (strcmp(path, "/my_file") == 0) {
        // If the path is the specific file, read its contents.
        strcpy(buf, "Hello World\n");
        return strlen("Hello World\n");
    }
    return -ENOENT;
}