#include "fs.h"
#include "raw.h"
#include "convert.h"
unsigned char sector[512];
char sb_32[32];
int byte_am=0;
void superblock(){
    for(int i = 0;i<512;i++){
    sector[i] = 0;
    }
    itos(tots(),sb_32);
    for(int i = 0;i<32;i++){
    sector[i] = sb_32[i];
    }
    ata_write_sector(33, sector);
}
//search for free block in allocation table
int allocation_manager(){
    for(int i = 0;i<512;i++){
    sector[i] = 0;
    }
    while(byte_am < 4096){
        if(read_sector_bit(byte_am, 34)==0){
            write_sector_bit(byte_am, 1, 34);
            return byte_am;
        }
        else{
            byte_am+=1;
        }
    }
    return -1; // No free block found
}
void install(){

    for(int i = 0;i<512;i+=1){
       write_sector_bit(34, i, 0);
    }

}