#ifndef __CONFIG_H_
#define __CONFIG_H_

#define CMD_ERR_GENERALERROR -1
#define JSONDOC_SIZE 350

class Config {
public:
  int Save();
  void Clear();
  int Load();
  int ShowFile();

private:

};

extern Config config;


#endif