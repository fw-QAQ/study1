package com.example.demo.service.impl;

import com.alibaba.dashscope.aigc.generation.Generation;
import com.alibaba.dashscope.aigc.generation.GenerationParam;
import com.alibaba.dashscope.aigc.generation.GenerationResult;
import com.alibaba.dashscope.aigc.generation.models.QwenParam;
import com.alibaba.dashscope.common.Message;
import com.alibaba.dashscope.common.MessageManager;
import com.alibaba.dashscope.common.Role;
import com.alibaba.dashscope.exception.InputRequiredException;
import com.alibaba.dashscope.exception.NoApiKeyException;
import com.alibaba.dashscope.utils.Constants;
import com.alibaba.dashscope.utils.JsonUtils;
import com.example.demo.service.AiService;
import io.reactivex.Flowable;
import org.springframework.http.MediaType;
import org.springframework.http.ResponseEntity;
import org.springframework.scheduling.annotation.Async;
import org.springframework.stereotype.Service;
import org.springframework.web.servlet.mvc.method.annotation.SseEmitter;
import org.springframework.web.servlet.mvc.method.annotation.StreamingResponseBody;

import java.nio.charset.StandardCharsets;
import java.util.Arrays;

@Service
public class AiServiceImpl implements AiService {
    @Override
    public String call(String message) {
        Generation gen = new Generation();
        MessageManager msgManager = new MessageManager(10);
        Message systemMsg =
                Message.builder().role(Role.SYSTEM.getValue()).content("You are a helpful assistant.").build();
        Message userMsg = Message.builder().role(Role.USER.getValue()).content(message).build();
        msgManager.add(systemMsg);
        msgManager.add(userMsg);
        Constants.apiKey = "sk-4e42d7087ac0468288e00c1e471928af";
        QwenParam param =
                QwenParam.builder().model(Generation.Models.QWEN_TURBO).messages(msgManager.get())
                        .resultFormat(QwenParam.ResultFormat.MESSAGE)
                        .build();
        GenerationResult result = null;
        try {
            result = gen.call(param);
        } catch (NoApiKeyException | InputRequiredException e) {
            throw new RuntimeException(e);
        }
        System.out.println(result);
        return result.toString();
    }

    @Override
    public ResponseEntity<StreamingResponseBody> streamCallWithMessage(String content) {
        Generation gen = new Generation();
        Message userMsg =
                Message.builder().role(Role.USER.getValue()).content(content).build();
        Constants.apiKey = "sk-4e42d7087ac0468288e00c1e471928af";
        GenerationParam param = GenerationParam.builder()
                .model("qwen-turbo")
                .messages(Arrays.asList(userMsg))
                .resultFormat(GenerationParam.ResultFormat.MESSAGE)
                .topP(0.8).enableSearch(true)
                .incrementalOutput(true)
                .build();
        return ResponseEntity.ok()
                .contentType(MediaType.APPLICATION_JSON)
                .body(outputStream -> {
                    Flowable<GenerationResult> generationResult = null;
                    try {
                        generationResult = gen.streamCall(param);
                    } catch (NoApiKeyException | InputRequiredException e) {
                        throw new RuntimeException(e);
                    }
                    generationResult.blockingForEach(message -> {
                        String jsonContent = JsonUtils.toJson(message.getOutput().getChoices().get(0).getMessage().getContent());
                        System.out.println(jsonContent);
                        outputStream.write(jsonContent.getBytes(StandardCharsets.UTF_8));
                        outputStream.flush();
                    });
                });
    }

    @Async
    @Override
    public void ssEmitterChat(String content, SseEmitter sseEmitter) {
        Generation gen = new Generation();
        Message userMsg =
                Message.builder().role(Role.USER.getValue()).content(content).build();
        Constants.apiKey = "sk-4e42d7087ac0468288e00c1e471928af";
        GenerationParam param = GenerationParam.builder()
                .model("qwen-turbo")
                .messages(Arrays.asList(userMsg))
                .resultFormat(GenerationParam.ResultFormat.MESSAGE)
                .topP(0.8).enableSearch(true)
                .incrementalOutput(true)
                .build();
        Flowable<GenerationResult> generationResult = null;
        StringBuffer fullContent = new StringBuffer();
        try {
            generationResult = gen.streamCall(param);
        } catch (NoApiKeyException | InputRequiredException e) {
            throw new RuntimeException(e);
        }
        generationResult.blockingForEach(message -> {
            String jsonContent = JsonUtils.toJson(message.getOutput().getChoices().get(0).getMessage().getContent());
            System.out.println(jsonContent);
            sseEmitter.send(jsonContent);
            fullContent.append(jsonContent);
        });
        System.out.println(fullContent);
    }
}
