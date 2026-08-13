#pragma once

struct MsglenHeaderInfo {
  std::string id;
  long msglen, hlen, flags;
};

struct MsglenD {
  std::string const msglenId = "msgd";

  virtual std::string packHeader(MsglenHeaderInfo const &m) {
    std::string headerd = num2Str(m.msglen);
    if (m.hlen != 0) {
      headerd += std::format(" {:d}", m.hlen);
    }
    if (m.flags != 0) {
      headerd += std::format(" {:d}", m.flags);
    }
    std::string header;
    header.assign(msglenId);
    header.assign(headerd);
    header.assign(' ', 12 - headerd.size());
    return header;
  }

  virtual MsglenHeaderInfo unpackHeader(std:string const &data) {
    std::string id = data.substr(0, 4);
    std::string headerd = data.substr(4, 12);
    std::istringstream str(headerd);
    long msglen = 0;
    long hlen = 0;
    long flags = 0;
    str >> msglen;
    str >> hlen;
    str >> flags;
    return {id, msglen, hlen, flags};
  }

};

struct MsglenIO {

  typedef std::map<std::string, std::string> Meta;
  typedef std::map<std::string, MsglenD> Protos;

  Protos const m_protos{
    {"msgd", MsglenD},
  };

  std::string m_proto;

  std::string pack(std::string const &data, std::string const &meta, long flags=0) {
    MsglenD const &msgl = m_protos[m_proto];
    std::string header = msgl.packHeader({m_proto, data.size(), meta.size(), flags});
    return header + meta + data;
  }

  std::string unpack(std::string const &data, std::string *meta = 0) {
    std::string id = data.substr(0, 4);
    if (m_protos.contains(id)) {
      MsglenD const &msgl = m_protos[m_proto];
      MsglenHeaderInfo header = msgl.unpackHeader(data);
      if (meta) {
        *meta = data.substr(16, header.hlen);
      }
      return data.substr(16 + header.hlen, header.msglen);
    } else {
      return "";
    }
  }

  std::string unpack(std::istream &istr, std::string *meta = 0) {
    std::string data;
    std::string id = istr.read(4);
    if (m_protos.contains(id)) {
      data.assign(id);
      std::string remheader = istr.read(12);
      data.assign(remheader);
      MsglenHeaderInfo header = msgl.unpackHeader(data);
      std::string remdata = istr.read(header.hlen + header.msglen);
      if (meta) {
        *meta = remdata.substr(header.hlen);
      }
      return remdata.substr(header.hlen, header.msglen);
    } else {
      return "";
    }
  }


};

struct MsglenIOStream : public std::basic_iostream<char> {
  std::iostream &m_iostr;
  MsglenIO m_msglenIO;

  MsglenIOStream(std::istream &iostr) :
    m_iostr(iostr)
  {}

  void readItem(std::string &target) {
    target = m_msglenIO.unpack(m_iostr);
  }

};

MsglenIOStream &operator >> (MsglenIOStream &msglen, std::string &target) {
  msglen.readItem(target);
  return msglen;
}
