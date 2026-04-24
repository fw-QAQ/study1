package com.example.demo.service;

import org.springframework.http.ResponseEntity;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;
import org.springframework.web.servlet.mvc.method.annotation.StreamingResponseBody;

public interface AiService {
    String call(String message);

    ResponseEntity<StreamingResponseBody> streamCallWithMessage(String content);

    void ssEmitterChat(String content, SseEmitter sseEmitter);
}
