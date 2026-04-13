// sha1 is 40char hex always...trying to store a file, directory listing ,commit...it has no name but only a hash


#pragma once
#include<string>
#include<sstream>
#include<iomanip>
#include<openssl/sha.h>


inline std::string sha1(const std::string& data){

    unsigned char hash[SHA_DIGEST_LENGTH];
    SHA1(
        reinterpret_cast<const unsigned char*>(data.c_str()),
        data.size(),
        hash 
    ); // expects 3 things in the openssl/sha1 func ie input data,size of data,output hash
  

std::ostringstream oss;
for(int i=0;i<SHA_DIGEST_LENGTH;++i){
    oss << std::hex << std::setw(2) << std::setfill('0') << (int)hash[i];
}
return oss.str();
}
