#include "product/application/storage_backend.hpp"
int main(){using namespace postlain::product;if(choose_storage_backend({true,true})!=StorageBackend::DirectAllFiles)return 1;if(choose_storage_backend({false,true})!=StorageBackend::SafTree)return 2;return choose_storage_backend({false,false})==StorageBackend::Unavailable?0:3;}
