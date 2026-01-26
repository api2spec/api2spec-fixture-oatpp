#include "oatpp/web/server/HttpConnectionHandler.hpp"
#include "oatpp/network/Server.hpp"
#include "oatpp/network/tcp/server/ConnectionProvider.hpp"
#include "oatpp/network/tcp/client/ConnectionProvider.hpp"
#include "oatpp/parser/json/mapping/ObjectMapper.hpp"
#include "oatpp/core/macro/codegen.hpp"
#include "oatpp/core/data/stream/BufferStream.hpp"
#include "oatpp/web/protocol/http/outgoing/StreamingBody.hpp"
#include "oatpp/web/protocol/http/outgoing/BufferBody.hpp"

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

#include <thread>
#include <chrono>
#include <atomic>
#include <sstream>

// ==================== DTOs ====================

#include OATPP_CODEGEN_BEGIN(DTO)

class HealthDto : public oatpp::DTO {
  DTO_INIT(HealthDto, DTO)
  DTO_FIELD(String, status);
  DTO_FIELD(String, version);
};

class UserDto : public oatpp::DTO {
  DTO_INIT(UserDto, DTO)
  DTO_FIELD(Int32, id);
  DTO_FIELD(String, name);
  DTO_FIELD(String, email);
};

class PostDto : public oatpp::DTO {
  DTO_INIT(PostDto, DTO)
  DTO_FIELD(Int32, id);
  DTO_FIELD(Int32, userId);
  DTO_FIELD(String, title);
  DTO_FIELD(String, body);
};

class ErrorDto : public oatpp::DTO {
  DTO_INIT(ErrorDto, DTO)
  DTO_FIELD(String, error);
};

#include OATPP_CODEGEN_END(DTO)

// ==================== Controller ====================

#include OATPP_CODEGEN_BEGIN(ApiController)

class MyController : public oatpp::web::server::api::ApiController {
public:
  MyController(const std::shared_ptr<ObjectMapper>& objectMapper)
    : oatpp::web::server::api::ApiController(objectMapper) {}

  ENDPOINT("GET", "/health", getHealth) {
    auto dto = HealthDto::createShared();
    dto->status = "ok";
    dto->version = "0.1.0";
    return createDtoResponse(Status::CODE_200, dto);
  }

  ENDPOINT("GET", "/health/ready", getReady) {
    auto dto = HealthDto::createShared();
    dto->status = "ready";
    dto->version = "0.1.0";
    return createDtoResponse(Status::CODE_200, dto);
  }

  ENDPOINT("GET", "/users", getUsers) {
    auto users = oatpp::Vector<oatpp::Object<UserDto>>::createShared();
    auto u1 = UserDto::createShared(); u1->id = 1; u1->name = "Alice"; u1->email = "alice@example.com";
    auto u2 = UserDto::createShared(); u2->id = 2; u2->name = "Bob"; u2->email = "bob@example.com";
    users->push_back(u1); users->push_back(u2);
    return createDtoResponse(Status::CODE_200, users);
  }

  ENDPOINT("GET", "/users/{id}", getUser, PATH(Int32, id)) {
    if (id == 999) {
      auto error = ErrorDto::createShared();
      error->error = "User not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    auto dto = UserDto::createShared();
    dto->id = id; dto->name = "Sample User"; dto->email = "user@example.com";
    return createDtoResponse(Status::CODE_200, dto);
  }

  ENDPOINT("POST", "/users", createUser, BODY_DTO(Object<UserDto>, user)) {
    if (!user->name || user->name->empty() || !user->email || user->email->empty()) {
      auto error = ErrorDto::createShared();
      error->error = "Name and email are required";
      return createDtoResponse(Status::CODE_400, error);
    }
    user->id = 1;
    return createDtoResponse(Status::CODE_201, user);
  }

  ENDPOINT("PUT", "/users/{id}", updateUser, PATH(Int32, id), BODY_DTO(Object<UserDto>, user)) {
    if (id == 999) {
      auto error = ErrorDto::createShared();
      error->error = "User not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    user->id = id;
    return createDtoResponse(Status::CODE_200, user);
  }

  ENDPOINT("DELETE", "/users/{id}", deleteUser, PATH(Int32, id)) {
    if (id == 999) {
      auto error = ErrorDto::createShared();
      error->error = "User not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    return createResponse(Status::CODE_204, "");
  }

  ENDPOINT("GET", "/users/{userId}/posts", getUserPosts, PATH(Int32, userId)) {
    if (userId == 999) {
      auto error = ErrorDto::createShared();
      error->error = "User not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    auto posts = oatpp::Vector<oatpp::Object<PostDto>>::createShared();
    auto p = PostDto::createShared(); p->id = 1; p->userId = userId; p->title = "User Post"; p->body = "Content";
    posts->push_back(p);
    return createDtoResponse(Status::CODE_200, posts);
  }

  ENDPOINT("GET", "/posts", getPosts) {
    auto posts = oatpp::Vector<oatpp::Object<PostDto>>::createShared();
    auto p1 = PostDto::createShared(); p1->id = 1; p1->userId = 1; p1->title = "First Post"; p1->body = "Hello world";
    auto p2 = PostDto::createShared(); p2->id = 2; p2->userId = 1; p2->title = "Second Post"; p2->body = "Another post";
    posts->push_back(p1); posts->push_back(p2);
    return createDtoResponse(Status::CODE_200, posts);
  }

  ENDPOINT("GET", "/posts/{id}", getPost, PATH(Int32, id)) {
    if (id == 999) {
      auto error = ErrorDto::createShared();
      error->error = "Post not found";
      return createDtoResponse(Status::CODE_404, error);
    }
    auto dto = PostDto::createShared();
    dto->id = id; dto->userId = 1; dto->title = "Sample Post"; dto->body = "Post body";
    return createDtoResponse(Status::CODE_200, dto);
  }

  ENDPOINT("POST", "/posts", createPost, BODY_DTO(Object<PostDto>, post)) {
    if (!post->title || post->title->empty() || !post->body || post->body->empty()) {
      auto error = ErrorDto::createShared();
      error->error = "Title and body are required";
      return createDtoResponse(Status::CODE_400, error);
    }
    post->id = 1;
    return createDtoResponse(Status::CODE_201, post);
  }
};

#include OATPP_CODEGEN_END(ApiController)

// ==================== Test Components ====================

class TestComponent {
public:
  std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper> objectMapper;
  std::shared_ptr<oatpp::network::tcp::server::ConnectionProvider> serverConnectionProvider;
  std::shared_ptr<oatpp::web::server::HttpRouter> router;
  std::shared_ptr<MyController> controller;
  std::shared_ptr<oatpp::web::server::HttpConnectionHandler> connectionHandler;
  std::shared_ptr<oatpp::network::Server> server;
  std::thread serverThread;
  std::atomic<bool> serverRunning{false};

  TestComponent() {
    objectMapper = oatpp::parser::json::mapping::ObjectMapper::createShared();
    serverConnectionProvider = oatpp::network::tcp::server::ConnectionProvider::createShared({"localhost", 8181, oatpp::network::Address::IP_4});
    router = oatpp::web::server::HttpRouter::createShared();
    controller = std::make_shared<MyController>(objectMapper);
    router->addController(controller);
    connectionHandler = oatpp::web::server::HttpConnectionHandler::createShared(router);
  }

  void startServer() {
    server = std::make_shared<oatpp::network::Server>(serverConnectionProvider, connectionHandler);
    serverRunning = true;
    serverThread = std::thread([this]() {
      server->run();
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(200)); // Wait for server to start
  }

  void stopServer() {
    if (server) {
      server->stop();
      serverConnectionProvider->stop();
      if (serverThread.joinable()) {
        serverThread.join();
      }
      serverRunning = false;
    }
  }

  ~TestComponent() {
    stopServer();
  }
};

// Simple HTTP client using raw sockets
class SimpleHttpClient {
private:
  std::string host;
  int port;

public:
  SimpleHttpClient(const std::string& h, int p) : host(h), port(p) {}

  struct Response {
    int statusCode;
    std::string body;
  };

  Response request(const std::string& method, const std::string& path, const std::string& body = "") {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) {
      throw std::runtime_error("Failed to create socket");
    }

    struct sockaddr_in serverAddr{};
    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(port);
    inet_pton(AF_INET, "127.0.0.1", &serverAddr.sin_addr);

    if (connect(sock, (struct sockaddr*)&serverAddr, sizeof(serverAddr)) < 0) {
      close(sock);
      throw std::runtime_error("Failed to connect");
    }

    std::ostringstream request;
    request << method << " " << path << " HTTP/1.1\r\n";
    request << "Host: " << host << ":" << port << "\r\n";
    request << "Connection: close\r\n";
    if (!body.empty()) {
      request << "Content-Type: application/json\r\n";
      request << "Content-Length: " << body.size() << "\r\n";
    }
    request << "\r\n";
    if (!body.empty()) {
      request << body;
    }

    std::string reqStr = request.str();
    send(sock, reqStr.c_str(), reqStr.size(), 0);

    std::string responseData;
    char buffer[4096];
    ssize_t bytesRead;
    while ((bytesRead = recv(sock, buffer, sizeof(buffer) - 1, 0)) > 0) {
      buffer[bytesRead] = '\0';
      responseData += buffer;
    }

    close(sock);

    Response response;
    // Parse status code
    size_t statusStart = responseData.find(' ');
    if (statusStart != std::string::npos) {
      response.statusCode = std::stoi(responseData.substr(statusStart + 1, 3));
    }

    // Parse body (after double CRLF)
    size_t bodyStart = responseData.find("\r\n\r\n");
    if (bodyStart != std::string::npos) {
      response.body = responseData.substr(bodyStart + 4);
    }

    return response;
  }
};

// ==================== Tests ====================

void runHealthTests(SimpleHttpClient& client, std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper>& objectMapper) {
  OATPP_LOGI("TEST", "=== Health Endpoint Tests ===");

  // Test GET /health
  {
    auto response = client.request("GET", "/health");
    OATPP_ASSERT(response.statusCode == 200);
    auto dto = objectMapper->readFromString<oatpp::Object<HealthDto>>(response.body);
    OATPP_ASSERT(dto != nullptr);
    OATPP_ASSERT(dto->status == "ok");
    OATPP_ASSERT(dto->version == "0.1.0");
    OATPP_LOGI("TEST", "[PASS] GET /health returns 200 with status 'ok'");
  }

  // Test GET /health/ready
  {
    auto response = client.request("GET", "/health/ready");
    OATPP_ASSERT(response.statusCode == 200);
    auto dto = objectMapper->readFromString<oatpp::Object<HealthDto>>(response.body);
    OATPP_ASSERT(dto != nullptr);
    OATPP_ASSERT(dto->status == "ready");
    OATPP_LOGI("TEST", "[PASS] GET /health/ready returns 200 with status 'ready'");
  }
}

void runUserTests(SimpleHttpClient& client, std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper>& objectMapper) {
  OATPP_LOGI("TEST", "=== User Endpoint Tests ===");

  // Test GET /users
  {
    auto response = client.request("GET", "/users");
    OATPP_ASSERT(response.statusCode == 200);
    auto body = objectMapper->readFromString<oatpp::Vector<oatpp::Object<UserDto>>>(response.body);
    OATPP_ASSERT(body != nullptr);
    OATPP_ASSERT(body->size() == 2);
    OATPP_ASSERT(body[0]->name == "Alice");
    OATPP_ASSERT(body[1]->name == "Bob");
    OATPP_LOGI("TEST", "[PASS] GET /users returns 200 with list of users");
  }

  // Test GET /users/{id} - success
  {
    auto response = client.request("GET", "/users/1");
    OATPP_ASSERT(response.statusCode == 200);
    auto body = objectMapper->readFromString<oatpp::Object<UserDto>>(response.body);
    OATPP_ASSERT(body != nullptr);
    OATPP_ASSERT(body->id == 1);
    OATPP_LOGI("TEST", "[PASS] GET /users/1 returns 200 with user data");
  }

  // Test GET /users/{id} - not found
  {
    auto response = client.request("GET", "/users/999");
    OATPP_ASSERT(response.statusCode == 404);
    OATPP_LOGI("TEST", "[PASS] GET /users/999 returns 404 not found");
  }

  // Test POST /users - success
  {
    auto user = UserDto::createShared();
    user->name = "Charlie";
    user->email = "charlie@example.com";
    auto jsonBody = objectMapper->writeToString(user);
    auto response = client.request("POST", "/users", jsonBody->c_str());
    OATPP_ASSERT(response.statusCode == 201);
    auto body = objectMapper->readFromString<oatpp::Object<UserDto>>(response.body);
    OATPP_ASSERT(body != nullptr);
    OATPP_ASSERT(body->name == "Charlie");
    OATPP_ASSERT(body->email == "charlie@example.com");
    OATPP_ASSERT(body->id == 1);
    OATPP_LOGI("TEST", "[PASS] POST /users returns 201 with created user");
  }

  // Test POST /users - bad request (missing name)
  {
    auto response = client.request("POST", "/users", "{\"email\":\"test@example.com\"}");
    OATPP_ASSERT(response.statusCode == 400);
    OATPP_LOGI("TEST", "[PASS] POST /users without name returns 400");
  }

  // Test POST /users - bad request (missing email)
  {
    auto response = client.request("POST", "/users", "{\"name\":\"Test\"}");
    OATPP_ASSERT(response.statusCode == 400);
    OATPP_LOGI("TEST", "[PASS] POST /users without email returns 400");
  }

  // Test PUT /users/{id} - success
  {
    auto user = UserDto::createShared();
    user->name = "Updated Name";
    user->email = "updated@example.com";
    auto jsonBody = objectMapper->writeToString(user);
    auto response = client.request("PUT", "/users/1", jsonBody->c_str());
    OATPP_ASSERT(response.statusCode == 200);
    auto body = objectMapper->readFromString<oatpp::Object<UserDto>>(response.body);
    OATPP_ASSERT(body != nullptr);
    OATPP_ASSERT(body->id == 1);
    OATPP_ASSERT(body->name == "Updated Name");
    OATPP_LOGI("TEST", "[PASS] PUT /users/1 returns 200 with updated user");
  }

  // Test PUT /users/{id} - not found
  {
    auto response = client.request("PUT", "/users/999", "{\"name\":\"Updated\",\"email\":\"updated@example.com\"}");
    OATPP_ASSERT(response.statusCode == 404);
    OATPP_LOGI("TEST", "[PASS] PUT /users/999 returns 404 not found");
  }

  // Test DELETE /users/{id} - success
  {
    auto response = client.request("DELETE", "/users/1");
    OATPP_ASSERT(response.statusCode == 204);
    OATPP_LOGI("TEST", "[PASS] DELETE /users/1 returns 204 no content");
  }

  // Test DELETE /users/{id} - not found
  {
    auto response = client.request("DELETE", "/users/999");
    OATPP_ASSERT(response.statusCode == 404);
    OATPP_LOGI("TEST", "[PASS] DELETE /users/999 returns 404 not found");
  }

  // Test GET /users/{userId}/posts - success
  {
    auto response = client.request("GET", "/users/1/posts");
    OATPP_ASSERT(response.statusCode == 200);
    auto body = objectMapper->readFromString<oatpp::Vector<oatpp::Object<PostDto>>>(response.body);
    OATPP_ASSERT(body != nullptr);
    OATPP_ASSERT(body->size() >= 1);
    OATPP_ASSERT(body[0]->userId == 1);
    OATPP_LOGI("TEST", "[PASS] GET /users/1/posts returns 200 with user posts");
  }

  // Test GET /users/{userId}/posts - user not found
  {
    auto response = client.request("GET", "/users/999/posts");
    OATPP_ASSERT(response.statusCode == 404);
    OATPP_LOGI("TEST", "[PASS] GET /users/999/posts returns 404 not found");
  }
}

void runPostTests(SimpleHttpClient& client, std::shared_ptr<oatpp::parser::json::mapping::ObjectMapper>& objectMapper) {
  OATPP_LOGI("TEST", "=== Post Endpoint Tests ===");

  // Test GET /posts
  {
    auto response = client.request("GET", "/posts");
    OATPP_ASSERT(response.statusCode == 200);
    auto body = objectMapper->readFromString<oatpp::Vector<oatpp::Object<PostDto>>>(response.body);
    OATPP_ASSERT(body != nullptr);
    OATPP_ASSERT(body->size() == 2);
    OATPP_ASSERT(body[0]->title == "First Post");
    OATPP_ASSERT(body[1]->title == "Second Post");
    OATPP_LOGI("TEST", "[PASS] GET /posts returns 200 with list of posts");
  }

  // Test GET /posts/{id} - success
  {
    auto response = client.request("GET", "/posts/1");
    OATPP_ASSERT(response.statusCode == 200);
    auto body = objectMapper->readFromString<oatpp::Object<PostDto>>(response.body);
    OATPP_ASSERT(body != nullptr);
    OATPP_ASSERT(body->id == 1);
    OATPP_LOGI("TEST", "[PASS] GET /posts/1 returns 200 with post data");
  }

  // Test GET /posts/{id} - not found
  {
    auto response = client.request("GET", "/posts/999");
    OATPP_ASSERT(response.statusCode == 404);
    OATPP_LOGI("TEST", "[PASS] GET /posts/999 returns 404 not found");
  }

  // Test POST /posts - success
  {
    auto post = PostDto::createShared();
    post->userId = 1;
    post->title = "New Post";
    post->body = "New post content";
    auto jsonBody = objectMapper->writeToString(post);
    auto response = client.request("POST", "/posts", jsonBody->c_str());
    OATPP_ASSERT(response.statusCode == 201);
    auto body = objectMapper->readFromString<oatpp::Object<PostDto>>(response.body);
    OATPP_ASSERT(body != nullptr);
    OATPP_ASSERT(body->title == "New Post");
    OATPP_ASSERT(body->id == 1);
    OATPP_LOGI("TEST", "[PASS] POST /posts returns 201 with created post");
  }

  // Test POST /posts - bad request (missing title)
  {
    auto response = client.request("POST", "/posts", "{\"userId\":1,\"body\":\"Content\"}");
    OATPP_ASSERT(response.statusCode == 400);
    OATPP_LOGI("TEST", "[PASS] POST /posts without title returns 400");
  }

  // Test POST /posts - bad request (missing body)
  {
    auto response = client.request("POST", "/posts", "{\"userId\":1,\"title\":\"Title\"}");
    OATPP_ASSERT(response.statusCode == 400);
    OATPP_LOGI("TEST", "[PASS] POST /posts without body returns 400");
  }
}

int main() {
  oatpp::base::Environment::init();

  int result = 0;

  try {
    TestComponent component;
    component.startServer();

    SimpleHttpClient client("localhost", 8181);

    runHealthTests(client, component.objectMapper);
    runUserTests(client, component.objectMapper);
    runPostTests(client, component.objectMapper);

    component.stopServer();

    OATPP_LOGI("TEST", "");
    OATPP_LOGI("TEST", "=================================");
    OATPP_LOGI("TEST", "ALL TESTS PASSED!");
    OATPP_LOGI("TEST", "=================================");

  } catch (const std::exception& e) {
    OATPP_LOGE("TEST", "Test failed with exception: %s", e.what());
    result = 1;
  }

  oatpp::base::Environment::destroy();

  return result;
}
