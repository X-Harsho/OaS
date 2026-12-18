#include "fs.h"
#include "raw.h"
#include "convert.h"
unsigned char sector[512];
char sb_32[32];
int byte_am=0;
// start with secure sector
int start_sector=33;
void superblock(){
    for(int i = 0;i<512;i++){
    sector[i] = 0;
    }
    itos(tots(),sb_32);
    for(int i = 0;i<32;i++){
    sector[i] = sb_32[i];
    }
    ata_write_sector(start_sector, sector);
}
//search for free block in allocation table
int allocation_manager(){
    for(int i = 0;i<512;i++){
    sector[i] = 0;
    }
    while(byte_am < 4096){
        if(read_bit_in_sector(start_sector+1, byte_am)==0){
            write_bit_in_sector(start_sector+1, byte_am, 1);
            return byte_am;
        }
        else{
            byte_am+=1;
        }
    }
    return -1; // No free block found
}
void install(){
    for(int i = 0;i<4095;i+=1){
       write_bit_in_sector(start_sector+1, i, 0);
    }
}
void file_metadata(char func[1]){
    


}
void directory_structure(char func[1]){
    if(func[0]=='c'){


    }


}
void data_storage(){


}