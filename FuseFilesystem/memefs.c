#define FUSE_USE_VERSION 35
#include <fuse3/fuse.h>
#include <stdio.h>
#include <stdlib.h>
#include <errno.h>
#include <string.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <sys/time.h>
#include <sys/types.h>
#include <sys/stat.h>
int memefs_getattr(const char *, struct stat *, struct fuse_file_info *fi); //Retrieves file attributes, the metadata (permissions, size, timestamps).
int memefs_readdir(const char *, void *, fuse_fill_dir_t, off_t, struct fuse_file_info *, enum fuse_readdir_flags); //List directory contents
int memefs_open(const char *, struct fuse_file_info *); //Validate file existence and open it.
int memefs_read(const char *path, char *buf, size_t size, off_t off, struct fuse_file_info *fi); //Read data from an open file descriptor.

//Part 2
int memefs_create(const char *path, mode_t mode, struct fuse_file_info *fi); //Create a file
int memefs_write(const char *path, const char *buf, size_t size, off_t off, struct fuse_file_info *fi); //Write data to an open file descriptor
int memefs_truncate(const char *path, off_t size, struct fuse_file_info *fi); //Truncate a file to a specified size
int memefs_unlink(const char *path); //Delete a file

int load_superblock(); //Load the superblock from the filesystem image
int load_directory(); //Load the directory from the filesystem image

#define N_ENTRIES 224
#define BLOCK_SIZE 512

//Because I'm lazy
#define ini(n) for (int i = 0;i < n; ++i)
#define inj(n) for (int j = 0;j < n; ++j)
#define inis(n) for (size_t i = 0; i < n; ++i)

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

typedef struct memefs_dirent
{
    uint16_t mode;     
    uint16_t start_block;
    char     name[11];
    uint8_t  unused;
    uint8_t  bcd_time[8];
    uint32_t size;
    uint16_t uid;        
    uint16_t gid;
} __attribute__((packed)) memefs_dirent_t;

static char* image_file;
static char* mount_point;
static int image_descriptor = -1;
static int dir_count = 0; //directory count
static memefs_superblock_t sb;
static memefs_dirent_t dir_entries[N_ENTRIES];
static uint16_t fat_table[256]; // FAT table for block size of 512 bytes




static struct fuse_operations ops = {
    .getattr = memefs_getattr,
    .readdir = memefs_readdir,
    .open = memefs_open,
    .read = memefs_read,
    .create = memefs_create,
    .write = memefs_write,
    .truncate = memefs_truncate,
    .unlink = memefs_unlink,
};



int main(int argc, char*argv[]){

    if (argc != 3) {
        printf("Incorrect number of arguments\n");
        return 1;
    }
    
    image_file = argv[1];
    mount_point = argv[2];
    image_descriptor = open(image_file, O_RDWR);

    //This will create the mount directory if it does not exist
    struct stat st;
    if (stat(mount_point, &st) == -1) {
        if (mkdir(mount_point, 0755) == -1) {
            return -errno; // Error creating directory
        }
    }else {
        if (!S_ISDIR(st.st_mode)) {
            return -ENOTDIR; // Not a directory
        }
    }

    load_superblock();
    load_directory();
    
    ini (256) {
        fat_table[i] = ntohs(fat_table[i]);
    }

    return fuse_main(argc - 1, &argv[1], &ops, NULL);
    

}



int load_superblock() {
    /*
        This function loads the superblock from the filesystem image. It reads the superblock
        block from the image file and populates the sb structure with the superblock data.
        The function returns 0 on success or an error code on failure.
    */
    int fd = open(image_file, O_RDONLY);

    //Returns an error if the file descriptor is invalid
    if (fd < 0){
        return -errno;
    }

    //Moves to a specific offset in the file to read the superblock
    if (lseek(fd, 255 * BLOCK_SIZE, SEEK_SET) < 0){
        perror("Error finding superblock");
        close(fd);
        return -1;
    }

    //Reads the superblock from the file
    if (read(fd, &sb, sizeof(sb)) != sizeof(sb)){
        perror("Error reading superblock");
        close(fd);
        return -1;
    }
    close(fd);

    //Sets superblock attributes
    sb.main_fat        = ntohs(sb.main_fat);
    sb.main_fat_size   = ntohs(sb.main_fat_size);
    sb.backup_fat      = ntohs(sb.backup_fat);
    sb.backup_fat_size = ntohs(sb.backup_fat_size);
    sb.directory_start = ntohs(sb.directory_start);
    sb.directory_size  = ntohs(sb.directory_size);
    sb.num_user_blocks = ntohs(sb.num_user_blocks);
    sb.first_user_block= ntohs(sb.first_user_block);
    

    if (memcmp(sb.signature,"?MEMEFS++CMSC421",16)!=0)
        return -EINVAL;
    

    return 0;

}

int load_directory(){
    /*
        This function loads the directory entries from the filesystem image. It reads the directory
        block from the image file and populates the dir_entries array with the directory entries.
        The function returns 0 on success or an error code on failure.
    */
    int fd = open(image_file, O_RDONLY);
    if (fd < 0){
        return -errno;
    }

    off_t dOffset = (sb.directory_start - sb.directory_size + 1) * BLOCK_SIZE;


    size_t bytes = sb.directory_size * BLOCK_SIZE;
    uint8_t *buffer = malloc(bytes);

    lseek(fd, dOffset, SEEK_SET);
    read(fd, buffer, bytes);

    inis (bytes / 32){
        memefs_dirent_t *entry = (memefs_dirent_t *)(buffer + i*32);
        if (!entry->mode && entry->name[0] == '\0')
            continue;                       

        dir_entries[dir_count] = *entry;  
        dir_entries[dir_count].mode = ntohs(entry->mode);
        dir_entries[dir_count].start_block = ntohs(entry->start_block);
        dir_entries[dir_count].size = ntohl(entry->size);
        dir_entries[dir_count].uid  = ntohs(entry->uid);
        dir_entries[dir_count].gid  = ntohs(entry->gid);
        dir_entries[dir_count].name[11] = '\0';

        ++dir_count;
    }
    close(fd);
    free(buffer);
    return 0;
}


static off_t get_offset(int n){
    /*
        This function calculates the offset of a directory entry in the filesystem image.
        It takes the index of the directory entry as input and returns the offset in bytes.
        The function assumes that each directory entry is 32 bytes long and that there are
        16 entries per block.
    */
    int block = sb.directory_start - (n / 16);
    int offset = (n % 16) * sizeof(memefs_dirent_t);
    return (off_t)block * BLOCK_SIZE + offset;
}

int memefs_getattr(const char* path, struct stat* stbuf, struct fuse_file_info *fi){
    //This function retrieves file attributes

    (void)fi; //Suppresses Warnings

    //
    memset(stbuf, 0, sizeof(struct stat));
    if (strcmp(path, "/") == 0) {
        stbuf->st_mode = S_IFDIR | 0755; // Directory
        stbuf->st_nlink = 2; // Number of links
        return 0;
    }

    //Loops through the directory entries to find the file, then it 
    ini (dir_count){
        if (strcmp(path + 1, dir_entries[i].name) == 0) { // Compare with directory entries
            stbuf->st_mode = dir_entries[i].mode;
            stbuf->st_size = dir_entries[i].size;
            stbuf->st_uid = dir_entries[i].uid;
            stbuf->st_gid = dir_entries[i].gid;
            stbuf->st_nlink = 1; // Number of links
            return 0;
        }
    }
    return -ENOENT; // File not found
}
int memefs_readdir(const char* path, void* buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info* fi, enum fuse_readdir_flags flags){

    (void)offset, (void)fi, (void)flags;//Suppresses Warnings

    //This function lists the contents of a directory
    if (strcmp(path, "/") != 0) {
        return -ENOENT; // Only root directory is supported
    }
    filler(buf, ".", NULL, 0, 0);
    filler(buf, "..", NULL, 0, 0);

    //Loops through each directory entry and adds it to the buffer, so it can be displayed
    ini (dir_count){
        if (dir_entries[i].mode) {
            filler(buf, dir_entries[i].name, NULL, 0, 0);
        }
    }
    return 0;
}
int memefs_open(const char* path, struct fuse_file_info* fi){
    /*
        This function opens a file in the filesystem. It checks for the existence of the file
        and retrieves its metadata. It also sets the file handle for further operations.
        The function returns 0 on success or an error code on failure.
    */

    if (path[0] == '/') {
        path++; // Skip leading '/'
    }

    //Loops through the directory entries to find the file
    ini (dir_count){
        if (strcmp(path, dir_entries[i].name) == 0) {
            fi->fh = i; // Store index in file handle
            return 0;
        }
    }
    return -ENOENT; // File not found
}
int memefs_read(const char *path, char *buf, size_t size, off_t off, struct fuse_file_info *fi){

    /*
        This function reads data from a file in the filesystem. It handles block allocation and
        updates the file size in the directory entry. It also updates the FAT table to reflect
        the changes in block allocation.
        The function returns the number of bytes read or an error code on failure.
    */

    (void)path;//Suppresses Warnings
    const memefs_dirent_t *dir_entry = &dir_entries[fi->fh];

    size_t end = 0;
    while (end < size) {
        uint16_t block = dir_entry->start_block;
        off_t offset = off + end;
        // Find the block corresponding to the offset
        while (block != 0xFFFF && offset >= BLOCK_SIZE) {
            block = fat_table[block];
            offset -= BLOCK_SIZE;
        }
        if (block == 0xFFFF) {
            break; // No more blocks
        }
        // Calculate the block offset and number of bytes to read
        off_t block_offset = offset % BLOCK_SIZE;
        size_t bytes_to_read = BLOCK_SIZE - block_offset;

        //if (bytes_to_read > dir_entry->size - (off + end)) {
            //bytes_to_read = dir_entry->size - (off + end);
        //}
        if (bytes_to_read > size - end) {
            bytes_to_read = size - end;
        }

        // Read from the image file
        lseek(image_descriptor, block * BLOCK_SIZE + block_offset, SEEK_SET);
        read(image_descriptor, buf + end, bytes_to_read);
        end += bytes_to_read;
    }
    return end;
    
}

//Part 2
int memefs_create(const char *path, mode_t mode, struct fuse_file_info *fi){

    /*
        This function creates a new file in the filesystem. It checks for existing files with the same name,
        finds a free block in the FAT table, and writes the new file's metadata to the directory entry.
        The function returns 0 on success or an error code on failure.
    */

    const char *name;
    if (path[0] == '/') {
        name = path + 1; // Skip leading '/'
    } else {
        name = path;
    }

    // loops through the directory entries to make sure the file does not already exists
    ini (dir_count){
        if (strcmp(name, dir_entries[i].name) == 0) {
            return -EEXIST; // File already exists
        }
    }

    //This loops throught the directory entries until an unused entry is found
    int free_entry = -1;
    ini (N_ENTRIES){
        if (dir_entries[i].mode == 0) { // Unused entry
            free_entry = i;
            break;
        }
    }
    if (free_entry == -1) {
        return -ENOSPC; // No free entry available
    }



    // Find a free block in the FAT table
    uint16_t free_block = 0xFFFF;
    for (int i = sb.first_user_block; i < sb.num_user_blocks + sb.first_user_block; ++i) {
        if (!fat_table[i]) { // Free block
            free_block = i;
            break;
        }
    }
    if (free_block == 0xFFFF) {
        return -ENOSPC; // No free block available
    }

    fat_table[free_block] = 0xFFFF; // Mark block as used

    memefs_dirent_t *entry = &dir_entries[free_entry];
    memset(entry, 0, sizeof(*entry));
    strncpy(entry->name, name, 11);
    entry->mode = S_IFREG | (mode & 0777); // Regular file
    entry->start_block = free_block;
    entry->size = 0;
    entry->uid = getuid();
    entry->gid = getgid();

    if (free_entry >= dir_count) {
        dir_count = free_entry + 1; // Update directory count
    }

    // Write the directory entry to the image file and convert to network byte order
    memefs_dirent_t tmp = *entry;
    tmp.mode = htons(tmp.mode);
    tmp.start_block = htons(tmp.start_block);
    tmp.size = htonl(tmp.size);
    tmp.uid = htons(tmp.uid);
    tmp.gid = htons(tmp.gid);

    pwrite(image_descriptor, &tmp, sizeof(memefs_dirent_t), get_offset(free_entry)); // Write the directory entry

    uint8_t zeros[512]={0};
    pwrite(image_descriptor, zeros, 512, (off_t)free_block*512); // Write zeros to the block

    

    //write back FAT (main & backup)
    uint16_t on_disk[256];
    for (int i=0;i<256;i++) on_disk[i] = htons(fat_table[i]);
    pwrite(image_descriptor, on_disk, 512, (off_t)sb.main_fat*512);
    pwrite(image_descriptor, on_disk, 512, (off_t)sb.backup_fat*512);

    //write back the one 512‑byte directory block
    int dir_blk = sb.directory_start - (free_entry/16);
    memefs_dirent_t disk_block[16];
    ini (16){
        memefs_dirent_t tmp = dir_entries[(sb.directory_start - dir_blk) * 16 + i];
        tmp.mode = htons(tmp.mode);
        tmp.start_block = htons(tmp.start_block);
        tmp.size = htonl(tmp.size);
        tmp.uid = htons(tmp.uid);
        tmp.gid = htons(tmp.gid);
        disk_block[i] = tmp;
    }
    pwrite(image_descriptor, disk_block, 512, (off_t)dir_blk*512);

    fsync(image_descriptor); // Flush changes to disk

    fi->fh = free_entry; // Store index in file handle
    return 0;

}
int memefs_write(const char *path, const char *buf, size_t size, off_t off, struct fuse_file_info *fi){

    /*
        This function writes data to a file in the filesystem. It handles block allocation and updates
        the file size in the directory entry. It also updates the FAT table to reflect the changes
        in block allocation.
        The function returns the number of bytes written or an error code on failure.
    */

    (void)path;//Suppresses Warnings


    
    struct memefs_dirent *dir_entry = &dir_entries[fi->fh]; // get the directory entry for the file stored in fi->fh
    size_t written = 0;

    //iterates through the buffer and writes to the file
    while (written < size){
        uint32_t block_offset = (off + written) % BLOCK_SIZE;

        uint16_t block = dir_entry->start_block;
    

        size_t bytes_to_write = BLOCK_SIZE - block_offset;
        if (bytes_to_write > size - written) {
            bytes_to_write = size - written;
        }

        off_t next_offset = (off_t)block * BLOCK_SIZE + block_offset;
        ssize_t bytes_written = pwrite(image_descriptor, buf + written, bytes_to_write, next_offset);
        if (bytes_written < 0) {
            return -errno; // Error writing to file
        }
        written += bytes_written;
    }

    // Update the size of the file if needed
    if (off + written > dir_entry->size) {
        dir_entry->size = (uint32_t)(off + written);
        
    }
    // Write the directory entry to the image file and convert to network byte order
    memefs_dirent_t tmp1 = *dir_entry;
    tmp1.mode = htons(tmp1.mode);
    tmp1.start_block = htons(tmp1.start_block);
    tmp1.size = htonl(tmp1.size);
    tmp1.uid = htons(tmp1.uid);
    tmp1.gid = htons(tmp1.gid);

    // Write the updated directory entry back to the image file
    pwrite(image_descriptor, &tmp1 , sizeof(memefs_dirent_t), get_offset(fi->fh)); // Write the directory entry

    //Converts from host to network byte order and stores the updated size
    uint16_t temp[256];
    ini (256){
        temp[i] = htons(fat_table[i]);
    } 

    // Write the FAT table back to the image file
    pwrite(image_descriptor, temp, 512, (off_t)sb.main_fat * BLOCK_SIZE);
    pwrite(image_descriptor, temp, 512, (off_t)sb.backup_fat * BLOCK_SIZE);
    
    
    int dir_blk = sb.directory_start - (fi->fh / 16);// Get the block number of the directory
    memefs_dirent_t disk_block[16];


    ini (16){// Loop through the directory entries and convert to network byte order
        memefs_dirent_t tmp2 = dir_entries[(sb.directory_start - dir_blk) * 16 + i];
        tmp2.mode = htons(tmp2.mode);
        tmp2.start_block = htons(tmp2.start_block);
        tmp2.size = htonl(tmp2.size);
        tmp2.uid = htons(tmp2.uid);
        tmp2.gid = htons(tmp2.gid);
        disk_block[i] = tmp2;
    }
    // Write the updated directory entry back to the image file
    pwrite(image_descriptor, disk_block, 512, (off_t)dir_blk * BLOCK_SIZE);
    fsync(image_descriptor); 
    return written;
}

int memefs_unlink(const char *path){

    /*
        This function deletes a file from the filesystem. It frees the blocks associated with the file
        and updates the directory entry to mark it as unused. It also updates the FAT table to reflect
        the changes in block allocation.
        The function returns 0 on success or an error code on failure.
    */

    const char *name;
    if (path[0] == '/') {
        name = path + 1; // Skip leading '/'
    } else {
        name = path;
    }

    ini (dir_count){
        if (!dir_entries[i].mode || strcmp(name, dir_entries[i].name) != 0) {
            continue; // Skip unused entries
        }

        uint16_t block = dir_entries[i].start_block;


        memset(&dir_entries[i], 0, sizeof(memefs_dirent_t)); // Clear the entry

        while (block != 0xFFFF && block) {// Free the blocks
            uint16_t next_block = fat_table[block];
            fat_table[block] = 0; 
            block = next_block;
        }

        memefs_dirent_t unused_entry = {0};
        pwrite(image_descriptor, &unused_entry, sizeof(memefs_dirent_t), get_offset(i)); // Write the unused entry

        
        uint16_t temp[256];
        // Convert to network byte order
        for (int j = 0; j < 256; ++j) {
            temp[j] = htons(fat_table[j]);
        }
        pwrite(image_descriptor, temp, 512, (off_t)sb.main_fat * BLOCK_SIZE);
        pwrite(image_descriptor, temp, 512, (off_t)sb.backup_fat * BLOCK_SIZE);

        int dir_block = sb.directory_start - (i / 16);
        memefs_dirent_t disk_block[16];
        inj (16){
            memefs_dirent_t tmp = dir_entries[(sb.directory_start - dir_block) * 16 + j];
            tmp.mode = htons(tmp.mode);
            tmp.start_block = htons(tmp.start_block);
            tmp.size = htonl(tmp.size);
            tmp.uid = htons(tmp.uid);
            tmp.gid = htons(tmp.gid);
            disk_block[j] = tmp;
        }
        pwrite(image_descriptor, disk_block, 512, (off_t)dir_block * BLOCK_SIZE);

        fsync(image_descriptor); 
        return 0; // Success
    }
    return -ENOENT; // File not found
}

int memefs_truncate(const char *path, off_t size, struct fuse_file_info *fi){

    /*
        This function truncates a file to a specified size. It frees or allocates blocks as needed.
        It updates the file size in the directory entry and writes the changes back to the image file.
        It also updates the FAT table to reflect the changes in block allocation.
        The function returns 0 on success or an error code on failure.
    */
    (void)path;//Suppresses Warnings

    if (!fi){
        return -EINVAL; // Invalid file handle
    }

    memefs_dirent_t *dir_entry = &dir_entries[fi->fh]; // get the directory entry for the file stored in fi->fh

    // Check for valid size
    if (size < 0 || size > (off_t)sb.num_user_blocks * BLOCK_SIZE) { 
        return -EINVAL; // Invalid size
    }

    
    off_t old_size = dir_entry->size;
    if (size == old_size) {
        return 0; // No change needed
    }

    if (size < old_size) {
        // Truncate the file
        uint16_t block = dir_entry->start_block;
        off_t offset = size;

        // Find the block corresponding to the offset and free the blocks
        while (block != 0xFFFF && offset >= BLOCK_SIZE) {
            uint16_t next_block = fat_table[block];
            fat_table[block] = 0; 
            block = next_block;
            offset -= BLOCK_SIZE;
        }
    }else{
        // Extend the file
        uint16_t block = dir_entry->start_block;
        off_t offset = old_size;

        // Find the last block of the file and link new blocks
        while (block != 0xFFFF && offset < size) {
            uint16_t next_block = fat_table[block];
            if (next_block == 0xFFFF) {
                // Find a free block in the FAT table
                for (int i = sb.first_user_block; i < sb.num_user_blocks + sb.first_user_block; ++i) {
                    if (!fat_table[i]) { // Free block
                        next_block = i;
                        break;
                    }
                }
                if (next_block == 0xFFFF) {
                    return -ENOSPC; // No free block available
                }
                fat_table[block] = next_block; // Link the new block
            }
            block = next_block;
            offset += BLOCK_SIZE;
        }
    }

    // Update the size of the file
    dir_entry->size = (uint32_t)size;

    // Write the directory entry to the image file and convert to network byte order
    memefs_dirent_t tmp = *dir_entry;
    tmp.mode = htons(tmp.mode);
    tmp.start_block = htons(tmp.start_block);
    tmp.size = htonl(tmp.size);
    tmp.uid = htons(tmp.uid);
    tmp.gid = htons(tmp.gid);
    pwrite(image_descriptor, &tmp, sizeof(memefs_dirent_t), get_offset(fi->fh)); // Write the directory entry
    
    // Write the FAT table back to the image file
    uint16_t temp[256];
    ini (256){
        temp[i] = htons(fat_table[i]);
    }
    pwrite(image_descriptor, temp, 512, (off_t)sb.main_fat * BLOCK_SIZE);
    pwrite(image_descriptor, temp, 512, (off_t)sb.backup_fat * BLOCK_SIZE);
    
    fsync(image_descriptor); // Flush changes to disk
    return 0;
}