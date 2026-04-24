package com.example.demo.controller;

import com.example.demo.service.AiService;
import jakarta.servlet.http.HttpServletResponse;
import org.springframework.beans.factory.annotation.Autowired;
import org.springframework.http.MediaType;
import org.springframework.http.ResponseEntity;
import org.springframework.web.bind.annotation.CrossOrigin;
import org.springframework.web.bind.annotation.GetMapping;
import org.springframework.web.bind.annotation.RequestMapping;
import org.springframework.web.bind.annotation.RestController;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;
import org.springframework.web.servlet.mvc.method.annotation.StreamingResponseBody;

@RestController
@RequestMapping("/chat")
@CrossOrigin("*")
public class ChatController {

    @Autowired
    private AiService aiService;

    @GetMapping("/generate")
    public ResponseEntity<StreamingResponseBody> generate(String content) {
        return aiService.streamCallWithMessage(content);
    }

    @GetMapping(value = "/sseGenerate", produces = MediaType.TEXT_EVENT_STREAM_VALUE)
    public SseEmitter sseEmitterChat(String content, HttpServletResponse response) {
        response.setContentType("text/event-stream; charset=utf-8");
        SseEmitter sseEmitter = new SseEmitter();
        aiService.ssEmitterChat(content, sseEmitter);

        return sseEmitter;
    }
}
