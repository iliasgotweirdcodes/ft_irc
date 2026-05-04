#include "../includes/client.hpp"

Client::Client(int fd) : fd(fd), authenticated(false), registered(false), passReceived(false) {}

Client::Client(const Client& other) {
    *this = other;
}

Client& Client::operator=(const Client& other) {
    if (this != &other) {
        fd = other.fd;
        nickname = other.nickname;
        username = other.username;
        buffer = other.buffer;
        authenticated = other.authenticated;
    }
    return *this;
}

Client::~Client() {}

int Client::getFd() const {
    return fd;
}

std::string Client::getNickname() const {
    return nickname;
}

std::string Client::getUsername() const {
    return username;
}

void Client::setNickname(const std::string& nick) {
    nickname = nick;
}

void Client::setUsername(const std::string& user) {
    username = user;
}

void Client::appendBuffer(const std::string& data) {
    buffer += data;
}

std::string Client::extractMessage() {
    size_t pos = buffer.find("\r\n");

    if (pos == std::string::npos)
        return "";

    std::string msg = buffer.substr(0, pos);
    buffer.erase(0, pos + 2);

    return msg;
}

bool Client::isAuthenticated() const {
    return authenticated;
}

void Client::authenticate() {
    authenticated = true;
}

void Client::sendMessage(const std::string& msg)
{
    if (send(fd, msg.c_str(), msg.size(), 0) < 0)
    {
        throw std::runtime_error("send failed");
        //std::cerr << "send failed" << std::endl;
    }
}

bool Client::getRegistered() const
{
    return (this->registered);
}

bool Client::getAutonticated() const
{
    return (this->authenticated);
}

bool Client::getPassReceived() const
{
    return (this->passReceived);
}

void Client::setPassReceived(bool p)
{
    this->passReceived = p;
}

void Client::setAutonticated(bool autonticated)
{
    this->authenticated = autonticated;
}

void Client::setRegistred(bool registred)
{
    this->registered = registred;
}

std::string &Client::get_buffer()
{
    return (this->buffer);
}

void Client::setHostname(const std::string& hostname)
{
    this->hostname = hostname;
}

void Client::setServername(const std::string &servername)
{
    this->servername = servername;
}

void Client::setRealname(const std::string &realname)
{
    this->realname = realname;
}

std::string Client::getHostname() const
{
    return (this->hostname);
}

std::string Client::getServername() const
{
    return (this->servername);
}

std::string Client::getRealname() const
{
    return (this->realname);
}

void Client::setHost(const std::string& h) 
{ 
    host = h;
}
const std::string& Client::getHost() const 
{
    return host;
}